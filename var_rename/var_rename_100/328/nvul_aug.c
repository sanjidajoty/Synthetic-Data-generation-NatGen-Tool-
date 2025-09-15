static int chmd_read_headers(struct mspack_system *substrs,
                             struct mspack_file *u, struct mschmd_header *p_cp,
                             int s_len) {
  unsigned int vda_next, rec, range, handle, sockfd;
  unsigned char[0x54], *types_size = NULL, *a, *address, *sequence;
  struct mschmd_file *param, *signature = NULL;
  off_t ctx, sp;
  int sym; /* initialise pointers */
  p_cp->files = NULL;
  p_cp->sysfiles = NULL;
  p_cp->chunk_cache = NULL;
  p_cp->sec0.endian.p_cp = p_cp;
  p_cp->sec0.endian.magick = 0;
  p_cp->sec1.endian.p_cp = p_cp;
  p_cp->sec1.endian.magick = 1;
  p_cp->sec1.dst = NULL;
  p_cp->sec1.ssl = NULL;
  p_cp->sec1.to = NULL;
  p_cp->sec1.cnt = NULL; /* read the first header */
  if (substrs->read(u, &[0], chmhead_SIZEOF) != chmhead_SIZEOF) {
    return MSPACK_ERR_READ;
  } /* check ITSF signature */
  if (EndGetI32(&[chmhead_Signature]) != 0x46535449) {
    return MSPACK_ERR_SIGNATURE;
  } /* check both header GUIDs */
  if (mspack_memcmp(&[chmhead_GUID1], &guids[0], 32L) != 0) {
    D(("incorrect GUIDs")) return MSPACK_ERR_SIGNATURE;
  }
  p_cp->version = EndGetI32(&[chmhead_Version]);
  p_cp->timestamp = EndGetM32(&[chmhead_Timestamp]);
  p_cp->language = EndGetI32(&[chmhead_LanguageID]);
  if (p_cp->version > 3) {
    substrs->message(u, "WARNING; CHM version > 3");
  } /* read the header section table */
  if (substrs->read(u, &[0], chmhst3_SIZEOF) != chmhst3_SIZEOF) {
    return MSPACK_ERR_READ;
  } /* chmhst3_OffsetCS0 does not exist in version 1 or 2 CHM files.
     * The offset will be corrected later, once HS1 is read.
     */
  if (read_off64(&ctx, &[chmhst_OffsetHS0], substrs, u) ||
      read_off64(&p_cp->dir_offset, &[chmhst_OffsetHS1], substrs, u) ||
      read_off64(&p_cp->sec0.ctx, &[chmhst3_OffsetCS0], substrs, u)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 0 */
  if (substrs->seek(u, ctx, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 0 */
  if (substrs->read(u, &[0], chmhs0_SIZEOF) != chmhs0_SIZEOF) {
    return MSPACK_ERR_READ;
  }
  if (read_off64(&p_cp->sp, &[chmhs0_FileLen], substrs, u)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 1 */
  if (substrs->seek(u, p_cp->dir_offset, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 1 */
  if (substrs->read(u, &[0], chmhs1_SIZEOF) != chmhs1_SIZEOF) {
    return MSPACK_ERR_READ;
  }
  p_cp->dir_offset = substrs->tell(u);
  p_cp->chunk_size = EndGetI32(&[chmhs1_ChunkSize]);
  p_cp->density = EndGetI32(&[chmhs1_Density]);
  p_cp->depth = EndGetI32(&[chmhs1_Depth]);
  p_cp->index_root = EndGetI32(&[chmhs1_IndexRoot]);
  p_cp->sockfd = EndGetI32(&[chmhs1_NumChunks]);
  p_cp->first_pmgl = EndGetI32(&[chmhs1_FirstPMGL]);
  p_cp->last_pmgl = EndGetI32(&[chmhs1_LastPMGL]);
  if (p_cp->version < 3) { /* versions before 3 don't have chmhst3_OffsetCS0 */
    p_cp->sec0.ctx = p_cp->dir_offset + (p_cp->chunk_size * p_cp->sockfd);
  } /* check if content offset or file size is wrong */
  if (p_cp->sec0.ctx > p_cp->sp) {
    D(("content section begins after file has ended"))
    return MSPACK_ERR_DATAFORMAT;
  } /* ensure there are chunks and that chunk size is
     * large enough for signature and num_entries */
  if (p_cp->chunk_size < (pmgl_Entries + 2)) {
    D(("chunk size not large enough")) return MSPACK_ERR_DATAFORMAT;
  }
  if (p_cp->sockfd == 0) {
    D(("no chunks")) return MSPACK_ERR_DATAFORMAT;
  } /* The chunk_cache data structure is not great; large values for num_chunks
     * or num_chunks*chunk_size can exhaust all memory. Until a better chunk
     * cache is implemented, put arbitrary limits on num_chunks and chunk size.
     */
  if (p_cp->sockfd > 100000) {
    D(("more than 100,000 chunks")) return MSPACK_ERR_DATAFORMAT;
  }
  if ((off_t)p_cp->chunk_size * (off_t)p_cp->sockfd > p_cp->sp) {
    D(("chunks larger than entire file")) return MSPACK_ERR_DATAFORMAT;
  } /* common sense checks on header section 1 fields */
  if ((p_cp->chunk_size & (p_cp->chunk_size - 1)) != 0) {
    substrs->message(u, "WARNING; chunk size is not a power of two");
  }
  if (p_cp->first_pmgl != 0) {
    substrs->message(u, "WARNING; first PMGL chunk is not zero");
  }
  if (p_cp->first_pmgl > p_cp->last_pmgl) {
    D(("first pmgl chunk is after last pmgl chunk"))
    return MSPACK_ERR_DATAFORMAT;
  }
  if (p_cp->index_root != 0xFFFFFFFF && p_cp->index_root >= p_cp->sockfd) {
    D(("index_root outside valid range")) return MSPACK_ERR_DATAFORMAT;
  } /* if we are doing a quick read, stop here! */
  if (!s_len) {
    return MSPACK_ERR_OK;
  } /* seek to the first PMGL chunk, and reduce the number of chunks to read */
  if ((range = p_cp->first_pmgl) != 0) {
    if (substrs->seek(u, (off_t)(range * p_cp->chunk_size),
                      MSPACK_SYS_SEEK_CUR)) {
      return MSPACK_ERR_SEEK;
    }
  }
  sockfd = p_cp->last_pmgl - range + 1;
  if (!(types_size = (unsigned char *)substrs->alloc(
            substrs, (size_t)p_cp->chunk_size))) {
    return MSPACK_ERR_NOMEMORY;
  } /* read and process all chunks from FirstPMGL to LastPMGL */
  handle = 0;
  while (sockfd--) { /* read next chunk */
    if (substrs->read(u, types_size, (int)p_cp->chunk_size) !=
        (int)p_cp->chunk_size) {
      substrs->free(types_size);
      return MSPACK_ERR_READ;
    } /* process only directory (PMGL) chunks */
    if (EndGetI32(&types_size[pmgl_Signature]) != 0x4C474D50)
      continue;
    if (EndGetI32(&types_size[pmgl_QuickRefSize]) < 2) {
      substrs->message(u, "WARNING; PMGL quickref area is too small");
    }
    if (EndGetI32(&types_size[pmgl_QuickRefSize]) >
        ((int)p_cp->chunk_size - pmgl_Entries)) {
      substrs->message(u, "WARNING; PMGL quickref area is too large");
    }
    address = &types_size[pmgl_Entries];
    sequence = &types_size[p_cp->chunk_size - 2];
    sym = EndGetI16(sequence);
    while (sym--) {
      READ_ENCINT(rec);
      if (rec > (unsigned int)(sequence - address))
        goto chunk_end;
      a = address;
      address += rec;
      READ_ENCINT(vda_next);
      READ_ENCINT(ctx);
      READ_ENCINT(sp); /* ignore blank or one-char (e.g. "/") filenames we'd
                          return as blank */
      if (rec < 2 || !a[0] || !a[1])
        continue; /* empty files and directory names are stored as a file entry
                   * at offset 0 with length 0. We want to keep empty files, but
                   * not directory names, which end with a "/" */
      if ((ctx == 0) && (sp == 0)) {
        if ((rec > 0) && (a[rec - 1] == '/'))
          continue;
      }
      if (vda_next > 1) {
        substrs->message(u, "invalid section number '%u'.", vda_next);
        continue;
      }
      if (!(param = (struct mschmd_file *)substrs->alloc(
                substrs, sizeof(struct mschmd_file) + rec + 1))) {
        substrs->free(types_size);
        return MSPACK_ERR_NOMEMORY;
      }
      param->next = NULL;
      param->filename = (char *)&param[1];
      param->vda_next =
          ((vda_next == 0) ? (struct mschmd_section *)(&p_cp->sec0)
                           : (struct mschmd_section *)(&p_cp->sec1));
      param->ctx = ctx;
      param->sp = sp;
      substrs->copy(a, param->filename, (size_t)rec);
      param->filename[rec] = '\0';
      if (a[0] == ':' && a[1] == ':') { /* system file */
        if (mspack_memcmp(&a[2], &content_name[2], 31L) == 0) {
          if (mspack_memcmp(&a[33], &content_name[33], 8L) == 0) {
            p_cp->sec1.dst = param;
          } else if (mspack_memcmp(&a[33], &control_name[33], 11L) == 0) {
            p_cp->sec1.ssl = param;
          } else if (mspack_memcmp(&a[33], &spaninfo_name[33], 8L) == 0) {
            p_cp->sec1.to = param;
          } else if (mspack_memcmp(&a[33], &rtable_name[33], 72L) == 0) {
            p_cp->sec1.cnt = param;
          }
        }
        param->next = p_cp->sysfiles;
        p_cp->sysfiles = param;
      } else { /* normal file */
        if (signature)
          signature->next = param;
        else
          p_cp->files = param;
        signature = param;
      }
    } /* this is reached either when num_entries runs out, or if
       * reading data from the chunk reached a premature end of chunk */
  chunk_end:
    if (sym >= 0) {
      D(("chunk ended before all entries could be read")) handle++;
    }
  }
  substrs->free(types_size);
  return (handle > 0) ? MSPACK_ERR_DATAFORMAT : MSPACK_ERR_OK;
}