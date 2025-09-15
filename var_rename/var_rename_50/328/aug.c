static int chmd_read_headers(struct mspack_system *d, struct mspack_file *dummy,
                             struct mschmd_header *blue, int entire) {
  unsigned int section, name_len, ss, link_section_name, num_chunks;
  unsigned char x[0x54], *dest = NULL, *name, *unknown4, *vstart;
  struct mschmd_file *fi, *arg = NULL;
  off_t x1, length;
  int num_entries; /* initialise pointers */
  blue->files = NULL;
  blue->sysfiles = NULL;
  blue->chunk_cache = NULL;
  blue->sec0.base.blue = blue;
  blue->sec0.base.user_nodemask = 0;
  blue->sec1.base.blue = blue;
  blue->sec1.base.user_nodemask = 1;
  blue->sec1.net = NULL;
  blue->sec1.control = NULL;
  blue->sec1.spaninfo = NULL;
  blue->sec1.rtable = NULL; /* read the first header */
  if (d->read(dummy, &x[0], chmhead_SIZEOF) != chmhead_SIZEOF) {
    return MSPACK_ERR_READ;
  } /* check ITSF signature */
  if (EndGetI32(&x[chmhead_Signature]) != 0x46535449) {
    return MSPACK_ERR_SIGNATURE;
  } /* check both header GUIDs */
  if (mspack_memcmp(&x[chmhead_GUID1], &guids[0], 32L) != 0) {
    D(("incorrect GUIDs")) return MSPACK_ERR_SIGNATURE;
  }
  blue->version = EndGetI32(&x[chmhead_Version]);
  blue->timestamp = EndGetM32(&x[chmhead_Timestamp]);
  blue->language = EndGetI32(&x[chmhead_LanguageID]);
  if (blue->version > 3) {
    d->message(dummy, "WARNING; CHM version > 3");
  } /* read the header section table */
  if (d->read(dummy, &x[0], chmhst3_SIZEOF) != chmhst3_SIZEOF) {
    return MSPACK_ERR_READ;
  } /* chmhst3_OffsetCS0 does not exist in version 1 or 2 CHM files.
     * The offset will be corrected later, once HS1 is read.
     */
  if (read_off64(&x1, &x[chmhst_OffsetHS0], d, dummy) ||
      read_off64(&blue->dir_offset, &x[chmhst_OffsetHS1], d, dummy) ||
      read_off64(&blue->sec0.x1, &x[chmhst3_OffsetCS0], d, dummy)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 0 */
  if (d->seek(dummy, x1, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 0 */
  if (d->read(dummy, &x[0], chmhs0_SIZEOF) != chmhs0_SIZEOF) {
    return MSPACK_ERR_READ;
  }
  if (read_off64(&blue->length, &x[chmhs0_FileLen], d, dummy)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 1 */
  if (d->seek(dummy, blue->dir_offset, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 1 */
  if (d->read(dummy, &x[0], chmhs1_SIZEOF) != chmhs1_SIZEOF) {
    return MSPACK_ERR_READ;
  }
  blue->dir_offset = d->tell(dummy);
  blue->chunk_size = EndGetI32(&x[chmhs1_ChunkSize]);
  blue->density = EndGetI32(&x[chmhs1_Density]);
  blue->depth = EndGetI32(&x[chmhs1_Depth]);
  blue->index_root = EndGetI32(&x[chmhs1_IndexRoot]);
  blue->num_chunks = EndGetI32(&x[chmhs1_NumChunks]);
  blue->first_pmgl = EndGetI32(&x[chmhs1_FirstPMGL]);
  blue->last_pmgl = EndGetI32(&x[chmhs1_LastPMGL]);
  if (blue->version < 3) { /* versions before 3 don't have chmhst3_OffsetCS0 */
    blue->sec0.x1 = blue->dir_offset + (blue->chunk_size * blue->num_chunks);
  } /* check if content offset or file size is wrong */
  if (blue->sec0.x1 > blue->length) {
    D(("content section begins after file has ended"))
    return MSPACK_ERR_DATAFORMAT;
  } /* ensure there are chunks and that chunk size is
     * large enough for signature and num_entries */
  if (blue->chunk_size < (pmgl_Entries + 2)) {
    D(("chunk size not large enough")) return MSPACK_ERR_DATAFORMAT;
  }
  if (blue->num_chunks == 0) {
    D(("no chunks")) return MSPACK_ERR_DATAFORMAT;
  } /* The chunk_cache data structure is not great; large values for num_chunks
     * or num_chunks*chunk_size can exhaust all memory. Until a better chunk
     * cache is implemented, put arbitrary limits on num_chunks and chunk size.
     */
  if (blue->num_chunks > 100000) {
    D(("more than 100,000 chunks")) return MSPACK_ERR_DATAFORMAT;
  }
  if ((off_t)blue->chunk_size * (off_t)blue->num_chunks > blue->length) {
    D(("chunks larger than entire file")) return MSPACK_ERR_DATAFORMAT;
  } /* common sense checks on header section 1 fields */
  if ((blue->chunk_size & (blue->chunk_size - 1)) != 0) {
    d->message(dummy, "WARNING; chunk size is not a power of two");
  }
  if (blue->first_pmgl != 0) {
    d->message(dummy, "WARNING; first PMGL chunk is not zero");
  }
  if (blue->first_pmgl > blue->last_pmgl) {
    D(("first pmgl chunk is after last pmgl chunk"))
    return MSPACK_ERR_DATAFORMAT;
  }
  if (blue->index_root != 0xFFFFFFFF && blue->index_root >= blue->num_chunks) {
    D(("index_root outside valid range")) return MSPACK_ERR_DATAFORMAT;
  } /* if we are doing a quick read, stop here! */
  if (!entire) {
    return MSPACK_ERR_OK;
  } /* seek to the first PMGL chunk, and reduce the number of chunks to read */
  if ((ss = blue->first_pmgl) != 0) {
    if (d->seek(dummy, (off_t)(ss * blue->chunk_size), MSPACK_SYS_SEEK_CUR)) {
      return MSPACK_ERR_SEEK;
    }
  }
  num_chunks = blue->last_pmgl - ss + 1;
  if (!(dest = (unsigned char *)d->alloc(d, (size_t)blue->chunk_size))) {
    return MSPACK_ERR_NOMEMORY;
  } /* read and process all chunks from FirstPMGL to LastPMGL */
  link_section_name = 0;
  while (num_chunks--) { /* read next chunk */
    if (d->read(dummy, dest, (int)blue->chunk_size) != (int)blue->chunk_size) {
      d->free(dest);
      return MSPACK_ERR_READ;
    } /* process only directory (PMGL) chunks */
    if (EndGetI32(&dest[pmgl_Signature]) != 0x4C474D50)
      continue;
    if (EndGetI32(&dest[pmgl_QuickRefSize]) < 2) {
      d->message(dummy, "WARNING; PMGL quickref area is too small");
    }
    if (EndGetI32(&dest[pmgl_QuickRefSize]) >
        ((int)blue->chunk_size - pmgl_Entries)) {
      d->message(dummy, "WARNING; PMGL quickref area is too large");
    }
    unknown4 = &dest[pmgl_Entries];
    vstart = &dest[blue->chunk_size - 2];
    num_entries = EndGetI16(vstart);
    while (num_entries--) {
      READ_ENCINT(name_len);
      if (name_len > (unsigned int)(vstart - unknown4))
        goto chunk_end; /* consider blank filenames to be an error */
      if (name_len == 0)
        goto chunk_end;
      name = unknown4;
      unknown4 += name_len;
      READ_ENCINT(section);
      READ_ENCINT(x1);
      READ_ENCINT(
          length); /* empty files and directory names are stored as a file entry
                    * at offset 0 with length 0. We want to keep empty files,
                    * but not directory names, which end with a "/" */
      if ((x1 == 0) && (length == 0)) {
        if ((name_len > 0) && (name[name_len - 1] == '/'))
          continue;
      }
      if (section > 1) {
        d->message(dummy, "invalid section number '%u'.", section);
        continue;
      }
      if (!(fi = (struct mschmd_file *)d->alloc(d, sizeof(struct mschmd_file) +
                                                       name_len + 1))) {
        d->free(dest);
        return MSPACK_ERR_NOMEMORY;
      }
      fi->next = NULL;
      fi->filename = (char *)&fi[1];
      fi->section = ((section == 0) ? (struct mschmd_section *)(&blue->sec0)
                                    : (struct mschmd_section *)(&blue->sec1));
      fi->x1 = x1;
      fi->length = length;
      d->copy(name, fi->filename, (size_t)name_len);
      fi->filename[name_len] = '\0';
      if (name[0] == ':' && name[1] == ':') { /* system file */
        if (mspack_memcmp(&name[2], &content_name[2], 31L) == 0) {
          if (mspack_memcmp(&name[33], &content_name[33], 8L) == 0) {
            blue->sec1.net = fi;
          } else if (mspack_memcmp(&name[33], &control_name[33], 11L) == 0) {
            blue->sec1.control = fi;
          } else if (mspack_memcmp(&name[33], &spaninfo_name[33], 8L) == 0) {
            blue->sec1.spaninfo = fi;
          } else if (mspack_memcmp(&name[33], &rtable_name[33], 72L) == 0) {
            blue->sec1.rtable = fi;
          }
        }
        fi->next = blue->sysfiles;
        blue->sysfiles = fi;
      } else { /* normal file */
        if (arg)
          arg->next = fi;
        else
          blue->files = fi;
        arg = fi;
      }
    } /* this is reached either when num_entries runs out, or if
       * reading data from the chunk reached a premature end of chunk */
  chunk_end:
    if (num_entries >= 0) {
      D(("chunk ended before all entries could be read")) link_section_name++;
    }
  }
  d->free(dest);
  return (link_section_name > 0) ? MSPACK_ERR_DATAFORMAT : MSPACK_ERR_OK;
}