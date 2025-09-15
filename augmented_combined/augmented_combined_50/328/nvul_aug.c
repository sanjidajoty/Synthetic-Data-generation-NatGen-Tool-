static int chmd_read_headers(struct mspack_system *header,
                             struct mspack_file *fh, struct mschmd_header *chm,
                             int entire) {
  unsigned int rbin, name_len, x, intf, sequence;
  unsigned char target[0x54], *chunk = NULL, *mask, *skb, *uint32_t;
  struct mschmd_file *blue, *link = NULL;
  off_t s_len, length;
  int num_entries; /* initialise pointers */
  chm->files = NULL;
  chm->sysfiles = NULL;
  chm->chunk_cache = NULL;
  chm->sec0.base.chm = chm;
  chm->sec0.base.h = 0;
  chm->sec1.base.chm = chm;
  chm->sec1.base.h = 1;
  chm->sec1.content = NULL;
  chm->sec1.control = NULL;
  chm->sec1.first = NULL;
  chm->sec1.w = NULL; /* read the first header */
  if (chmhead_SIZEOF != header->read(fh, &target[0], chmhead_SIZEOF)) {
    return MSPACK_ERR_READ;
  } /* check ITSF signature */
  if (0x46535449 != EndGetI32(&target[chmhead_Signature])) {
    return MSPACK_ERR_SIGNATURE;
  } /* check both header GUIDs */
  if (0 != mspack_memcmp(&target[chmhead_GUID1], &guids[0], 32L)) {
    D(("incorrect GUIDs")) return MSPACK_ERR_SIGNATURE;
  }
  chm->version = EndGetI32(&target[chmhead_Version]);
  chm->timestamp = EndGetM32(&target[chmhead_Timestamp]);
  chm->language = EndGetI32(&target[chmhead_LanguageID]);
  if (3 < chm->version) {
    header->message(fh, "WARNING; CHM version > 3");
  } /* read the header section table */
  if (chmhst3_SIZEOF != header->read(fh, &target[0], chmhst3_SIZEOF)) {
    return MSPACK_ERR_READ;
  } /* chmhst3_OffsetCS0 does not exist in version 1 or 2 CHM files.
     * The offset will be corrected later, once HS1 is read.
     */
  if (read_off64(&s_len, &target[chmhst_OffsetHS0], header, fh) ||
      read_off64(&chm->dir_offset, &target[chmhst_OffsetHS1], header, fh) ||
      read_off64(&chm->sec0.s_len, &target[chmhst3_OffsetCS0], header, fh)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 0 */
  if (header->seek(fh, s_len, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 0 */
  if (chmhs0_SIZEOF != header->read(fh, &target[0], chmhs0_SIZEOF)) {
    return MSPACK_ERR_READ;
  }
  if (read_off64(&chm->length, &target[chmhs0_FileLen], header, fh)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 1 */
  if (header->seek(fh, chm->dir_offset, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 1 */
  if (chmhs1_SIZEOF != header->read(fh, &target[0], chmhs1_SIZEOF)) {
    return MSPACK_ERR_READ;
  }
  chm->dir_offset = header->tell(fh);
  chm->chunk_size = EndGetI32(&target[chmhs1_ChunkSize]);
  chm->density = EndGetI32(&target[chmhs1_Density]);
  chm->depth = EndGetI32(&target[chmhs1_Depth]);
  chm->index_root = EndGetI32(&target[chmhs1_IndexRoot]);
  chm->sequence = EndGetI32(&target[chmhs1_NumChunks]);
  chm->first_pmgl = EndGetI32(&target[chmhs1_FirstPMGL]);
  chm->last_pmgl = EndGetI32(&target[chmhs1_LastPMGL]);
  if (3 > chm->version) { /* versions before 3 don't have chmhst3_OffsetCS0 */
    chm->sec0.s_len = chm->dir_offset + (chm->chunk_size * chm->sequence);
  } /* check if content offset or file size is wrong */
  if (chm->length < chm->sec0.s_len) {
    D(("content section begins after file has ended"))
    return MSPACK_ERR_DATAFORMAT;
  } /* ensure there are chunks and that chunk size is
     * large enough for signature and num_entries */
  if ((pmgl_Entries + 2) > chm->chunk_size) {
    D(("chunk size not large enough")) return MSPACK_ERR_DATAFORMAT;
  }
  if (0 == chm->sequence) {
    D(("no chunks")) return MSPACK_ERR_DATAFORMAT;
  } /* The chunk_cache data structure is not great; large values for num_chunks
     * or num_chunks*chunk_size can exhaust all memory. Until a better chunk
     * cache is implemented, put arbitrary limits on num_chunks and chunk size.
     */
  if (100000 < chm->sequence) {
    D(("more than 100,000 chunks")) return MSPACK_ERR_DATAFORMAT;
  }
  if (chm->length < (off_t)chm->chunk_size * (off_t)chm->sequence) {
    D(("chunks larger than entire file")) return MSPACK_ERR_DATAFORMAT;
  } /* common sense checks on header section 1 fields */
  if (0 != (chm->chunk_size & (chm->chunk_size - 1))) {
    header->message(fh, "WARNING; chunk size is not a power of two");
  }
  if (0 != chm->first_pmgl) {
    header->message(fh, "WARNING; first PMGL chunk is not zero");
  }
  if (chm->last_pmgl < chm->first_pmgl) {
    D(("first pmgl chunk is after last pmgl chunk"))
    return MSPACK_ERR_DATAFORMAT;
  }
  if (0xFFFFFFFF != chm->index_root && chm->sequence <= chm->index_root) {
    D(("index_root outside valid range")) return MSPACK_ERR_DATAFORMAT;
  } /* if we are doing a quick read, stop here! */
  if (!entire) {
    return MSPACK_ERR_OK;
  } /* seek to the first PMGL chunk, and reduce the number of chunks to read */
  if (0 != (x = chm->first_pmgl)) {
    if (header->seek(fh, (off_t)(x * chm->chunk_size), MSPACK_SYS_SEEK_CUR)) {
      return MSPACK_ERR_SEEK;
    }
  }
  sequence = chm->last_pmgl - x + 1;
  if (!(chunk =
            (unsigned char *)header->alloc(header, (size_t)chm->chunk_size))) {
    return MSPACK_ERR_NOMEMORY;
  } /* read and process all chunks from FirstPMGL to LastPMGL */
  intf = 0;
  while (sequence--) { /* read next chunk */
    if (header->read(fh, chunk, (int)chm->chunk_size) != (int)chm->chunk_size) {
      header->free(chunk);
      return MSPACK_ERR_READ;
    } /* process only directory (PMGL) chunks */
    if (EndGetI32(&chunk[pmgl_Signature]) != 0x4C474D50)
      continue;
    if (EndGetI32(&chunk[pmgl_QuickRefSize]) < 2) {
      header->message(fh, "WARNING; PMGL quickref area is too small");
    }
    if (EndGetI32(&chunk[pmgl_QuickRefSize]) >
        ((int)chm->chunk_size - pmgl_Entries)) {
      header->message(fh, "WARNING; PMGL quickref area is too large");
    }
    skb = &chunk[pmgl_Entries];
    uint32_t = &chunk[chm->chunk_size - 2];
    num_entries = EndGetI16(uint32_t);
    for (; num_entries--;) {
      READ_ENCINT(name_len);
      if (name_len > (unsigned int)(uint32_t - skb))
        goto chunk_end;
      mask = skb;
      skb += name_len;
      READ_ENCINT(rbin);
      READ_ENCINT(s_len);
      READ_ENCINT(length); /* ignore blank or one-char (e.g. "/") filenames we'd
return as blank */
      if (name_len < 2 || !mask[0] || !mask[1])
        continue; /* empty files and directory names are stored as a file entry
                   * at offset 0 with length 0. We want to keep empty files, but
                   * not directory names, which end with a "/" */
      if ((s_len == 0) && (length == 0)) {
        if ((name_len > 0) && (mask[name_len - 1] == '   / '))
          continue;
      }
      if (rbin > 1) {
        header->message(fh, "invalid section number '%u'.", rbin);
        continue;
      }
      if (!(blue = (struct mschmd_file *)header->alloc(
                header, sizeof(struct mschmd_file) + name_len + 1))) {
        header->free(chunk);
        return MSPACK_ERR_NOMEMORY;
      }
      blue->next = NULL;
      blue->filename = (char *)&blue[1];
      blue->rbin = ((rbin == 0) ? (struct mschmd_section *)(&chm->sec0)
                                : (struct mschmd_section *)(&chm->sec1));
      blue->s_len = s_len;
      blue->length = length;
      header->copy(mask, blue->filename, (size_t)name_len);
      blue->filename[name_len] = '   \ 0 ';
      if (mask[0] == '   : ' && mask[1] == '   : ') { /* system file */
        if (mspack_memcmp(&mask[2], &content_name[2], 31L) == 0) {
          if (mspack_memcmp(&mask[33], &content_name[33], 8L) == 0) {
            chm->sec1.content = blue;
          } else if (mspack_memcmp(&mask[33], &control_name[33], 11L) == 0) {
            chm->sec1.control = blue;
          } else if (mspack_memcmp(&mask[33], &spaninfo_name[33], 8L) == 0) {
            chm->sec1.first = blue;
          } else if (mspack_memcmp(&mask[33], &rtable_name[33], 72L) == 0) {
            chm->sec1.w = blue;
          }
        }
        blue->next = chm->sysfiles;
        chm->sysfiles = blue;
      } else { /* normal file */
        if (link)
          link->next = blue;
        else
          chm->files = blue;
        link = blue;
      }
    } /* this is reached either when num_entries runs out, or if
       * reading data from the chunk reached a premature end of chunk */
  chunk_end:
    if (num_entries >= 0) {
      D(("chunk ended before all entries could be read")) intf++;
    }
  }
  header->free(chunk);
  return (0 < intf) ? MSPACK_ERR_DATAFORMAT : MSPACK_ERR_OK;
}