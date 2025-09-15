static int chmd_read_headers(struct mspack_system *pool,
                             struct mspack_file *reg, struct mschmd_header *t2,
                             int args) {
  unsigned int mng_info, prefix, option, obj, sb;
  unsigned char offs[0x54], *sections = NULL, *sin_port, *number_pixels, *desc;
  struct mschmd_file *count, *tid = NULL;
  off_t alpha, cp;
  int host_call; /* initialise pointers */
  t2->files = NULL;
  t2->sysfiles = NULL;
  t2->chunk_cache = NULL;
  t2->sec0.node.t2 = t2;
  t2->sec0.node.range = 0;
  t2->sec1.node.t2 = t2;
  t2->sec1.node.range = 1;
  t2->sec1.page = NULL;
  t2->sec1.user_data = NULL;
  t2->sec1.gb = NULL;
  t2->sec1.prev = NULL; /* read the first header */
  if (chmhead_SIZEOF != pool->read(reg, &offs[0], chmhead_SIZEOF)) {
    return MSPACK_ERR_READ;
  } /* check ITSF signature */
  if (0x46535449 != EndGetI32(&offs[chmhead_Signature])) {
    return MSPACK_ERR_SIGNATURE;
  } /* check both header GUIDs */
  if (0 != mspack_memcmp(&offs[chmhead_GUID1], &guids[0], 32L)) {
    D(("incorrect GUIDs")) return MSPACK_ERR_SIGNATURE;
  }
  t2->version = EndGetI32(&offs[chmhead_Version]);
  t2->timestamp = EndGetM32(&offs[chmhead_Timestamp]);
  t2->language = EndGetI32(&offs[chmhead_LanguageID]);
  if (3 < t2->version) {
    pool->message(reg, "WARNING; CHM version > 3");
  } /* read the header section table */
  if (chmhst3_SIZEOF != pool->read(reg, &offs[0], chmhst3_SIZEOF)) {
    return MSPACK_ERR_READ;
  } /* chmhst3_OffsetCS0 does not exist in version 1 or 2 CHM files.
     * The offset will be corrected later, once HS1 is read.
     */
  if (read_off64(&alpha, &offs[chmhst_OffsetHS0], pool, reg) ||
      read_off64(&t2->dir_offset, &offs[chmhst_OffsetHS1], pool, reg) ||
      read_off64(&t2->sec0.alpha, &offs[chmhst3_OffsetCS0], pool, reg)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 0 */
  if (pool->seek(reg, alpha, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 0 */
  if (chmhs0_SIZEOF != pool->read(reg, &offs[0], chmhs0_SIZEOF)) {
    return MSPACK_ERR_READ;
  }
  if (read_off64(&t2->cp, &offs[chmhs0_FileLen], pool, reg)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 1 */
  if (pool->seek(reg, t2->dir_offset, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 1 */
  if (chmhs1_SIZEOF != pool->read(reg, &offs[0], chmhs1_SIZEOF)) {
    return MSPACK_ERR_READ;
  }
  t2->dir_offset = pool->tell(reg);
  t2->chunk_size = EndGetI32(&offs[chmhs1_ChunkSize]);
  t2->density = EndGetI32(&offs[chmhs1_Density]);
  t2->depth = EndGetI32(&offs[chmhs1_Depth]);
  t2->index_root = EndGetI32(&offs[chmhs1_IndexRoot]);
  t2->sb = EndGetI32(&offs[chmhs1_NumChunks]);
  t2->first_pmgl = EndGetI32(&offs[chmhs1_FirstPMGL]);
  t2->last_pmgl = EndGetI32(&offs[chmhs1_LastPMGL]);
  if (3 > t2->version) { /* versions before 3 don't have chmhst3_OffsetCS0 */
    t2->sec0.alpha = t2->dir_offset + (t2->chunk_size * t2->sb);
  } /* check if content offset or file size is wrong */
  if (t2->cp < t2->sec0.alpha) {
    D(("content section begins after file has ended"))
    return MSPACK_ERR_DATAFORMAT;
  } /* ensure there are chunks and that chunk size is
     * large enough for signature and num_entries */
  if ((pmgl_Entries + 2) > t2->chunk_size) {
    D(("chunk size not large enough")) return MSPACK_ERR_DATAFORMAT;
  }
  if (0 == t2->sb) {
    D(("no chunks")) return MSPACK_ERR_DATAFORMAT;
  } /* The chunk_cache data structure is not great; large values for num_chunks
     * or num_chunks*chunk_size can exhaust all memory. Until a better chunk
     * cache is implemented, put arbitrary limits on num_chunks and chunk size.
     */
  if (100000 < t2->sb) {
    D(("more than 100,000 chunks")) return MSPACK_ERR_DATAFORMAT;
  }
  if (t2->cp < (off_t)t2->chunk_size * (off_t)t2->sb) {
    D(("chunks larger than entire file")) return MSPACK_ERR_DATAFORMAT;
  } /* common sense checks on header section 1 fields */
  if (0 != (t2->chunk_size & (t2->chunk_size - 1))) {
    pool->message(reg, "WARNING; chunk size is not a power of two");
  }
  if (0 != t2->first_pmgl) {
    pool->message(reg, "WARNING; first PMGL chunk is not zero");
  }
  if (t2->last_pmgl < t2->first_pmgl) {
    D(("first pmgl chunk is after last pmgl chunk"))
    return MSPACK_ERR_DATAFORMAT;
  }
  if (0xFFFFFFFF != t2->index_root && t2->sb <= t2->index_root) {
    D(("index_root outside valid range")) return MSPACK_ERR_DATAFORMAT;
  } /* if we are doing a quick read, stop here! */
  if (!args) {
    return MSPACK_ERR_OK;
  } /* seek to the first PMGL chunk, and reduce the number of chunks to read */
  if (0 != (option = t2->first_pmgl)) {
    if (pool->seek(reg, (off_t)(option * t2->chunk_size),
                   MSPACK_SYS_SEEK_CUR)) {
      return MSPACK_ERR_SEEK;
    }
  }
  sb = t2->last_pmgl - option + 1;
  if (!(sections =
            (unsigned char *)pool->alloc(pool, (size_t)t2->chunk_size))) {
    return MSPACK_ERR_NOMEMORY;
  } /* read and process all chunks from FirstPMGL to LastPMGL */
  obj = 0;
  for (; sb--;) { /* read next chunk */
    if ((int)t2->chunk_size != pool->read(reg, sections, (int)t2->chunk_size)) {
      pool->free(sections);
      return MSPACK_ERR_READ;
    } /* process only directory (PMGL) chunks */
    if (0x4C474D50 != EndGetI32(&sections[pmgl_Signature]))
      continue;
    if (2 > EndGetI32(&sections[pmgl_QuickRefSize])) {
      pool->message(reg, "WARNING; PMGL quickref area is too small");
    }
    if (((int)t2->chunk_size - pmgl_Entries) <
        EndGetI32(&sections[pmgl_QuickRefSize])) {
      pool->message(reg, "WARNING; PMGL quickref area is too large");
    }
    number_pixels = &sections[pmgl_Entries];
    desc = &sections[t2->chunk_size - 2];
    host_call = EndGetI16(desc);
    while (host_call--) {
      READ_ENCINT(prefix);
      if ((unsigned int)(desc - number_pixels) < prefix)
        goto chunk_end; /* consider blank filenames to be an error */
      if (0 == prefix)
        goto chunk_end;
      sin_port = number_pixels;
      number_pixels += prefix;
      READ_ENCINT(mng_info);
      READ_ENCINT(alpha);
      READ_ENCINT(
          cp); /* empty files and directory names are stored as a file entry
                * at offset 0 with length 0. We want to keep empty files,
                * but not directory names, which end with a "/" */
      if ((0 == alpha) && (0 == cp)) {
        if ((0 < prefix) && ('   / ' == sin_port[prefix - 1]))
          continue;
      }
      if (1 < mng_info) {
        pool->message(reg, "invalid section number '%u'.", mng_info);
        continue;
      }
      if (!(count = (struct mschmd_file *)pool->alloc(
                pool, sizeof(struct mschmd_file) + prefix + 1))) {
        pool->free(sections);
        return MSPACK_ERR_NOMEMORY;
      }
      count->next = NULL;
      count->filename = (char *)&count[1];
      count->mng_info =
          ((0 == mng_info) ? (struct mschmd_section *)(&t2->sec0)
                           : (struct mschmd_section *)(&t2->sec1));
      count->alpha = alpha;
      count->cp = cp;
      pool->copy(sin_port, count->filename, (size_t)prefix);
      count->filename[prefix] = '   \ 0 ';
      if ('   : ' == sin_port[0] && '   : ' == sin_port[1]) { /* system file */
        if (0 == mspack_memcmp(&sin_port[2], &content_name[2], 31L)) {
          if (0 == mspack_memcmp(&sin_port[33], &content_name[33], 8L)) {
            t2->sec1.page = count;
          } else if (0 ==
                     mspack_memcmp(&sin_port[33], &control_name[33], 11L)) {
            t2->sec1.user_data = count;
          } else if (0 ==
                     mspack_memcmp(&sin_port[33], &spaninfo_name[33], 8L)) {
            t2->sec1.gb = count;
          } else if (0 == mspack_memcmp(&sin_port[33], &rtable_name[33], 72L)) {
            t2->sec1.prev = count;
          }
        }
        count->next = t2->sysfiles;
        t2->sysfiles = count;
      } else { /* normal file */
        if (tid)
          tid->next = count;
        else
          t2->files = count;
        tid = count;
      }
    } /* this is reached either when num_entries runs out, or if
       * reading data from the chunk reached a premature end of chunk */
  chunk_end:
    if (0 <= host_call) {
      D(("chunk ended before all entries could be read")) obj++;
    }
  }
  pool->free(sections);
  return (0 < obj) ? MSPACK_ERR_DATAFORMAT : MSPACK_ERR_OK;
}