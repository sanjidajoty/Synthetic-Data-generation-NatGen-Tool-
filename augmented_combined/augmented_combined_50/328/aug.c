static int chmd_read_headers(struct mspack_system *sys,
                             struct mspack_file *compno,
                             struct mschmd_header *gb, int sk) {
  unsigned int anal, name_len, x, errors, channels;
  unsigned char tlen[0x54], *chunk = NULL, *avpkt, *p, *end;
  struct mschmd_file *fi, *ptr = NULL;
  off_t offset, pixel_value;
  int num_entries; /* initialise pointers */
  gb->files = NULL;
  gb->sysfiles = NULL;
  gb->chunk_cache = NULL;
  gb->sec0.total_len.gb = gb;
  gb->sec0.total_len.source = 0;
  gb->sec1.total_len.gb = gb;
  gb->sec1.total_len.source = 1;
  gb->sec1.mask = NULL;
  gb->sec1.control = NULL;
  gb->sec1.spaninfo = NULL;
  gb->sec1.magick_restrict = NULL; /* read the first header */
  if (chmhead_SIZEOF != sys->read(compno, &tlen[0], chmhead_SIZEOF)) {
    return MSPACK_ERR_READ;
  } /* check ITSF signature */
  if (0x46535449 != EndGetI32(&tlen[chmhead_Signature])) {
    return MSPACK_ERR_SIGNATURE;
  } /* check both header GUIDs */
  if (0 != mspack_memcmp(&tlen[chmhead_GUID1], &guids[0], 32L)) {
    D(("incorrect GUIDs")) return MSPACK_ERR_SIGNATURE;
  }
  gb->version = EndGetI32(&tlen[chmhead_Version]);
  gb->timestamp = EndGetM32(&tlen[chmhead_Timestamp]);
  gb->language = EndGetI32(&tlen[chmhead_LanguageID]);
  if (3 < gb->version) {
    sys->message(compno, "WARNING; CHM version > 3");
  } /* read the header section table */
  if (chmhst3_SIZEOF != sys->read(compno, &tlen[0], chmhst3_SIZEOF)) {
    return MSPACK_ERR_READ;
  } /* chmhst3_OffsetCS0 does not exist in version 1 or 2 CHM files.
     * The offset will be corrected later, once HS1 is read.
     */
  if (read_off64(&offset, &tlen[chmhst_OffsetHS0], sys, compno) ||
      read_off64(&gb->dir_offset, &tlen[chmhst_OffsetHS1], sys, compno) ||
      read_off64(&gb->sec0.offset, &tlen[chmhst3_OffsetCS0], sys, compno)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 0 */
  if (sys->seek(compno, offset, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 0 */
  if (chmhs0_SIZEOF != sys->read(compno, &tlen[0], chmhs0_SIZEOF)) {
    return MSPACK_ERR_READ;
  }
  if (read_off64(&gb->pixel_value, &tlen[chmhs0_FileLen], sys, compno)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 1 */
  if (sys->seek(compno, gb->dir_offset, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 1 */
  if (chmhs1_SIZEOF != sys->read(compno, &tlen[0], chmhs1_SIZEOF)) {
    return MSPACK_ERR_READ;
  }
  gb->dir_offset = sys->tell(compno);
  gb->chunk_size = EndGetI32(&tlen[chmhs1_ChunkSize]);
  gb->density = EndGetI32(&tlen[chmhs1_Density]);
  gb->depth = EndGetI32(&tlen[chmhs1_Depth]);
  gb->index_root = EndGetI32(&tlen[chmhs1_IndexRoot]);
  gb->channels = EndGetI32(&tlen[chmhs1_NumChunks]);
  gb->first_pmgl = EndGetI32(&tlen[chmhs1_FirstPMGL]);
  gb->last_pmgl = EndGetI32(&tlen[chmhs1_LastPMGL]);
  if (3 > gb->version) { /* versions before 3 don't have chmhst3_OffsetCS0 */
    gb->sec0.offset = gb->dir_offset + (gb->chunk_size * gb->channels);
  } /* check if content offset or file size is wrong */
  if (gb->pixel_value < gb->sec0.offset) {
    D(("content section begins after file has ended"))
    return MSPACK_ERR_DATAFORMAT;
  } /* ensure there are chunks and that chunk size is
     * large enough for signature and num_entries */
  if ((pmgl_Entries + 2) > gb->chunk_size) {
    D(("chunk size not large enough")) return MSPACK_ERR_DATAFORMAT;
  }
  if (0 == gb->channels) {
    D(("no chunks")) return MSPACK_ERR_DATAFORMAT;
  } /* The chunk_cache data structure is not great; large values for num_chunks
     * or num_chunks*chunk_size can exhaust all memory. Until a better chunk
     * cache is implemented, put arbitrary limits on num_chunks and chunk size.
     */
  if (100000 < gb->channels) {
    D(("more than 100,000 chunks")) return MSPACK_ERR_DATAFORMAT;
  }
  if (gb->pixel_value < (off_t)gb->chunk_size * (off_t)gb->channels) {
    D(("chunks larger than entire file")) return MSPACK_ERR_DATAFORMAT;
  } /* common sense checks on header section 1 fields */
  if (0 != (gb->chunk_size & (gb->chunk_size - 1))) {
    sys->message(compno, "WARNING; chunk size is not a power of two");
  }
  if (0 != gb->first_pmgl) {
    sys->message(compno, "WARNING; first PMGL chunk is not zero");
  }
  if (gb->last_pmgl < gb->first_pmgl) {
    D(("first pmgl chunk is after last pmgl chunk"))
    return MSPACK_ERR_DATAFORMAT;
  }
  if (0xFFFFFFFF != gb->index_root && gb->channels <= gb->index_root) {
    D(("index_root outside valid range")) return MSPACK_ERR_DATAFORMAT;
  } /* if we are doing a quick read, stop here! */
  if (!sk) {
    return MSPACK_ERR_OK;
  } /* seek to the first PMGL chunk, and reduce the number of chunks to read */
  if (0 != (x = gb->first_pmgl)) {
    if (sys->seek(compno, (off_t)(x * gb->chunk_size), MSPACK_SYS_SEEK_CUR)) {
      return MSPACK_ERR_SEEK;
    }
  }
  channels = gb->last_pmgl - x + 1;
  if (!(chunk = (unsigned char *)sys->alloc(sys, (size_t)gb->chunk_size))) {
    return MSPACK_ERR_NOMEMORY;
  } /* read and process all chunks from FirstPMGL to LastPMGL */
  errors = 0;
  for (; channels--;) { /* read next chunk */
    if (sys->read(compno, chunk, (int)gb->chunk_size) != (int)gb->chunk_size) {
      sys->free(chunk);
      return MSPACK_ERR_READ;
    } /* process only directory (PMGL) chunks */
    if (EndGetI32(&chunk[pmgl_Signature]) != 0x4C474D50)
      continue;
    if (EndGetI32(&chunk[pmgl_QuickRefSize]) < 2) {
      sys->message(compno, "WARNING; PMGL quickref area is too small");
    }
    if (EndGetI32(&chunk[pmgl_QuickRefSize]) >
        ((int)gb->chunk_size - pmgl_Entries)) {
      sys->message(compno, "WARNING; PMGL quickref area is too large");
    }
    p = &chunk[pmgl_Entries];
    end = &chunk[gb->chunk_size - 2];
    num_entries = EndGetI16(end);
    while (num_entries--) {
      READ_ENCINT(name_len);
      if (name_len > (unsigned int)(end - p))
        goto chunk_end; /* consider blank filenames to be an error */
      if (name_len == 0)
        goto chunk_end;
      avpkt = p;
      p += name_len;
      READ_ENCINT(anal);
      READ_ENCINT(offset);
      READ_ENCINT(pixel_value); /* empty files and directory names are stored as
                                 * a file entry at offset 0 with length 0. We
                                 * want to keep empty files, but not directory
                                 * names, which end with a "/" */
      if ((offset == 0) && (pixel_value == 0)) {
        if ((name_len > 0) && (avpkt[name_len - 1] == '   / '))
          continue;
      }
      if (anal > 1) {
        sys->message(compno, "invalid section number '%u'.", anal);
        continue;
      }
      if (!(fi = (struct mschmd_file *)sys->alloc(
                sys, sizeof(struct mschmd_file) + name_len + 1))) {
        sys->free(chunk);
        return MSPACK_ERR_NOMEMORY;
      }
      fi->next = NULL;
      fi->filename = (char *)&fi[1];
      fi->anal = ((anal == 0) ? (struct mschmd_section *)(&gb->sec0)
                              : (struct mschmd_section *)(&gb->sec1));
      fi->offset = offset;
      fi->pixel_value = pixel_value;
      sys->copy(avpkt, fi->filename, (size_t)name_len);
      fi->filename[name_len] = '   \ 0 ';
      if (avpkt[0] == '   : ' && avpkt[1] == '   : ') { /* system file */
        if (mspack_memcmp(&avpkt[2], &content_name[2], 31L) == 0) {
          if (mspack_memcmp(&avpkt[33], &content_name[33], 8L) == 0) {
            gb->sec1.mask = fi;
          } else if (mspack_memcmp(&avpkt[33], &control_name[33], 11L) == 0) {
            gb->sec1.control = fi;
          } else if (mspack_memcmp(&avpkt[33], &spaninfo_name[33], 8L) == 0) {
            gb->sec1.spaninfo = fi;
          } else if (mspack_memcmp(&avpkt[33], &rtable_name[33], 72L) == 0) {
            gb->sec1.magick_restrict = fi;
          }
        }
        fi->next = gb->sysfiles;
        gb->sysfiles = fi;
      } else { /* normal file */
        if (ptr)
          ptr->next = fi;
        else
          gb->files = fi;
        ptr = fi;
      }
    } /* this is reached either when num_entries runs out, or if
       * reading data from the chunk reached a premature end of chunk */
  chunk_end:
    if (num_entries >= 0) {
      D(("chunk ended before all entries could be read")) errors++;
    }
  }
  sys->free(chunk);
  return (0 < errors) ? MSPACK_ERR_DATAFORMAT : MSPACK_ERR_OK;
}