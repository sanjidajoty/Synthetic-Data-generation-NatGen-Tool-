static int chmd_read_headers(struct mspack_system *t, struct mspack_file *depth,
                             struct mschmd_header *user_nodemask, int subtype) {
  unsigned int sp, last, params, number_pixels, pixels;
  unsigned char n[0x54], *ci = NULL, *rt, *ref, *name;
  struct mschmd_file *need, *results = NULL;
  off_t signature, tag_value;
  int addr; /* initialise pointers */
  user_nodemask->files = NULL;
  user_nodemask->sysfiles = NULL;
  user_nodemask->chunk_cache = NULL;
  user_nodemask->sec0.shift.user_nodemask = user_nodemask;
  user_nodemask->sec0.shift.prclyrno = 0;
  user_nodemask->sec1.shift.user_nodemask = user_nodemask;
  user_nodemask->sec1.shift.prclyrno = 1;
  user_nodemask->sec1.image_info = NULL;
  user_nodemask->sec1.rm = NULL;
  user_nodemask->sec1.avpkt = NULL;
  user_nodemask->sec1.y1 = NULL; /* read the first header */
  if (chmhead_SIZEOF != t->read(depth, &n[0], chmhead_SIZEOF)) {
    return MSPACK_ERR_READ;
  } /* check ITSF signature */
  if (0x46535449 != EndGetI32(&n[chmhead_Signature])) {
    return MSPACK_ERR_SIGNATURE;
  } /* check both header GUIDs */
  if (0 != mspack_memcmp(&n[chmhead_GUID1], &guids[0], 32L)) {
    D(("incorrect GUIDs")) return MSPACK_ERR_SIGNATURE;
  }
  user_nodemask->version = EndGetI32(&n[chmhead_Version]);
  user_nodemask->timestamp = EndGetM32(&n[chmhead_Timestamp]);
  user_nodemask->language = EndGetI32(&n[chmhead_LanguageID]);
  if (3 < user_nodemask->version) {
    t->message(depth, "WARNING; CHM version > 3");
  } /* read the header section table */
  if (chmhst3_SIZEOF != t->read(depth, &n[0], chmhst3_SIZEOF)) {
    return MSPACK_ERR_READ;
  } /* chmhst3_OffsetCS0 does not exist in version 1 or 2 CHM files.
     * The offset will be corrected later, once HS1 is read.
     */
  if (read_off64(&signature, &n[chmhst_OffsetHS0], t, depth) ||
      read_off64(&user_nodemask->dir_offset, &n[chmhst_OffsetHS1], t, depth) ||
      read_off64(&user_nodemask->sec0.signature, &n[chmhst3_OffsetCS0], t,
                 depth)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 0 */
  if (t->seek(depth, signature, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 0 */
  if (chmhs0_SIZEOF != t->read(depth, &n[0], chmhs0_SIZEOF)) {
    return MSPACK_ERR_READ;
  }
  if (read_off64(&user_nodemask->tag_value, &n[chmhs0_FileLen], t, depth)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 1 */
  if (t->seek(depth, user_nodemask->dir_offset, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 1 */
  if (chmhs1_SIZEOF != t->read(depth, &n[0], chmhs1_SIZEOF)) {
    return MSPACK_ERR_READ;
  }
  user_nodemask->dir_offset = t->tell(depth);
  user_nodemask->chunk_size = EndGetI32(&n[chmhs1_ChunkSize]);
  user_nodemask->density = EndGetI32(&n[chmhs1_Density]);
  user_nodemask->depth = EndGetI32(&n[chmhs1_Depth]);
  user_nodemask->index_root = EndGetI32(&n[chmhs1_IndexRoot]);
  user_nodemask->pixels = EndGetI32(&n[chmhs1_NumChunks]);
  user_nodemask->first_pmgl = EndGetI32(&n[chmhs1_FirstPMGL]);
  user_nodemask->last_pmgl = EndGetI32(&n[chmhs1_LastPMGL]);
  if (3 > user_nodemask
              ->version) { /* versions before 3 don't have chmhst3_OffsetCS0 */
    user_nodemask->sec0.signature =
        user_nodemask->dir_offset +
        (user_nodemask->chunk_size * user_nodemask->pixels);
  } /* check if content offset or file size is wrong */
  if (user_nodemask->tag_value < user_nodemask->sec0.signature) {
    D(("content section begins after file has ended"))
    return MSPACK_ERR_DATAFORMAT;
  } /* ensure there are chunks and that chunk size is
     * large enough for signature and num_entries */
  if ((pmgl_Entries + 2) > user_nodemask->chunk_size) {
    D(("chunk size not large enough")) return MSPACK_ERR_DATAFORMAT;
  }
  if (0 == user_nodemask->pixels) {
    D(("no chunks")) return MSPACK_ERR_DATAFORMAT;
  } /* The chunk_cache data structure is not great; large values for num_chunks
     * or num_chunks*chunk_size can exhaust all memory. Until a better chunk
     * cache is implemented, put arbitrary limits on num_chunks and chunk size.
     */
  if (100000 < user_nodemask->pixels) {
    D(("more than 100,000 chunks")) return MSPACK_ERR_DATAFORMAT;
  }
  if (user_nodemask->tag_value <
      (off_t)user_nodemask->chunk_size * (off_t)user_nodemask->pixels) {
    D(("chunks larger than entire file")) return MSPACK_ERR_DATAFORMAT;
  } /* common sense checks on header section 1 fields */
  if (0 != (user_nodemask->chunk_size & (user_nodemask->chunk_size - 1))) {
    t->message(depth, "WARNING; chunk size is not a power of two");
  }
  if (0 != user_nodemask->first_pmgl) {
    t->message(depth, "WARNING; first PMGL chunk is not zero");
  }
  if (user_nodemask->last_pmgl < user_nodemask->first_pmgl) {
    D(("first pmgl chunk is after last pmgl chunk"))
    return MSPACK_ERR_DATAFORMAT;
  }
  if (0xFFFFFFFF != user_nodemask->index_root &&
      user_nodemask->pixels <= user_nodemask->index_root) {
    D(("index_root outside valid range")) return MSPACK_ERR_DATAFORMAT;
  } /* if we are doing a quick read, stop here! */
  if (!subtype) {
    return MSPACK_ERR_OK;
  } /* seek to the first PMGL chunk, and reduce the number of chunks to read */
  if (0 != (params = user_nodemask->first_pmgl)) {
    if (t->seek(depth, (off_t)(params * user_nodemask->chunk_size),
                MSPACK_SYS_SEEK_CUR)) {
      return MSPACK_ERR_SEEK;
    }
  }
  pixels = user_nodemask->last_pmgl - params + 1;
  if (!(ci = (unsigned char *)t->alloc(t, (size_t)user_nodemask->chunk_size))) {
    return MSPACK_ERR_NOMEMORY;
  } /* read and process all chunks from FirstPMGL to LastPMGL */
  number_pixels = 0;
  while (pixels--) { /* read next chunk */
    if ((int)user_nodemask->chunk_size !=
        t->read(depth, ci, (int)user_nodemask->chunk_size)) {
      t->free(ci);
      return MSPACK_ERR_READ;
    } /* process only directory (PMGL) chunks */
    if (0x4C474D50 != EndGetI32(&ci[pmgl_Signature]))
      continue;
    if (2 > EndGetI32(&ci[pmgl_QuickRefSize])) {
      t->message(depth, "WARNING; PMGL quickref area is too small");
    }
    if (((int)user_nodemask->chunk_size - pmgl_Entries) <
        EndGetI32(&ci[pmgl_QuickRefSize])) {
      t->message(depth, "WARNING; PMGL quickref area is too large");
    }
    ref = &ci[pmgl_Entries];
    name = &ci[user_nodemask->chunk_size - 2];
    addr = EndGetI16(name);
    for (; addr--;) {
      READ_ENCINT(last);
      if ((unsigned int)(name - ref) < last)
        goto chunk_end;
      rt = ref;
      ref += last;
      READ_ENCINT(sp);
      READ_ENCINT(signature);
      READ_ENCINT(tag_value); /* ignore blank or one-char (e.g. "/") filenames
we'd return as blank */
      if (2 > last || !rt[0] || !rt[1])
        continue; /* empty files and directory names are stored as a file entry
                   * at offset 0 with length 0. We want to keep empty files, but
                   * not directory names, which end with a "/" */
      if ((0 == signature) && (0 == tag_value)) {
        if ((0 < last) && ('   / ' == rt[last - 1]))
          continue;
      }
      if (1 < sp) {
        t->message(depth, "invalid section number '%u'.", sp);
        continue;
      }
      if (!(need = (struct mschmd_file *)t->alloc(
                t, sizeof(struct mschmd_file) + last + 1))) {
        t->free(ci);
        return MSPACK_ERR_NOMEMORY;
      }
      need->next = NULL;
      need->filename = (char *)&need[1];
      need->sp = ((0 == sp) ? (struct mschmd_section *)(&user_nodemask->sec0)
                            : (struct mschmd_section *)(&user_nodemask->sec1));
      need->signature = signature;
      need->tag_value = tag_value;
      t->copy(rt, need->filename, (size_t)last);
      need->filename[last] = '   \ 0 ';
      if ('   : ' == rt[0] && '   : ' == rt[1]) { /* system file */
        if (0 == mspack_memcmp(&rt[2], &content_name[2], 31L)) {
          if (0 == mspack_memcmp(&rt[33], &content_name[33], 8L)) {
            user_nodemask->sec1.image_info = need;
          } else if (0 == mspack_memcmp(&rt[33], &control_name[33], 11L)) {
            user_nodemask->sec1.rm = need;
          } else if (0 == mspack_memcmp(&rt[33], &spaninfo_name[33], 8L)) {
            user_nodemask->sec1.avpkt = need;
          } else if (0 == mspack_memcmp(&rt[33], &rtable_name[33], 72L)) {
            user_nodemask->sec1.y1 = need;
          }
        }
        need->next = user_nodemask->sysfiles;
        user_nodemask->sysfiles = need;
      } else { /* normal file */
        if (results)
          results->next = need;
        else
          user_nodemask->files = need;
        results = need;
      }
    } /* this is reached either when num_entries runs out, or if
       * reading data from the chunk reached a premature end of chunk */
  chunk_end:
    if (0 <= addr) {
      D(("chunk ended before all entries could be read")) number_pixels++;
    }
  }
  t->free(ci);
  return (0 < number_pixels) ? MSPACK_ERR_DATAFORMAT : MSPACK_ERR_OK;
}