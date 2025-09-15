static int chmd_read_headers(struct mspack_system *sys, struct mspack_file *fh,
                             struct mschmd_header *ci, int entire) {
  unsigned int section, module, sample_size, errors, num_chunks;
  unsigned char buf[0x54], *chunk = NULL, *name, *offs, *swap;
  struct mschmd_file *section_name, *net = NULL;
  off_t s, length;
  int source; /* initialise pointers */
  ci->files = NULL;
  ci->sysfiles = NULL;
  ci->chunk_cache = NULL;
  ci->sec0.namelen.ci = ci;
  ci->sec0.namelen.g = 0;
  ci->sec1.namelen.ci = ci;
  ci->sec1.namelen.g = 1;
  ci->sec1.content = NULL;
  ci->sec1.scene = NULL;
  ci->sec1.dest = NULL;
  ci->sec1.rtable = NULL; /* read the first header */
  if (sys->read(fh, &buf[0], chmhead_SIZEOF) != chmhead_SIZEOF) {
    return MSPACK_ERR_READ;
  } /* check ITSF signature */
  if (EndGetI32(&buf[chmhead_Signature]) != 0x46535449) {
    return MSPACK_ERR_SIGNATURE;
  } /* check both header GUIDs */
  if (mspack_memcmp(&buf[chmhead_GUID1], &guids[0], 32L) != 0) {
    D(("incorrect GUIDs")) return MSPACK_ERR_SIGNATURE;
  }
  ci->version = EndGetI32(&buf[chmhead_Version]);
  ci->timestamp = EndGetM32(&buf[chmhead_Timestamp]);
  ci->language = EndGetI32(&buf[chmhead_LanguageID]);
  if (ci->version > 3) {
    sys->message(fh, "WARNING; CHM version > 3");
  } /* read the header section table */
  if (sys->read(fh, &buf[0], chmhst3_SIZEOF) != chmhst3_SIZEOF) {
    return MSPACK_ERR_READ;
  } /* chmhst3_OffsetCS0 does not exist in version 1 or 2 CHM files.
     * The offset will be corrected later, once HS1 is read.
     */
  if (read_off64(&s, &buf[chmhst_OffsetHS0], sys, fh) ||
      read_off64(&ci->dir_offset, &buf[chmhst_OffsetHS1], sys, fh) ||
      read_off64(&ci->sec0.s, &buf[chmhst3_OffsetCS0], sys, fh)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 0 */
  if (sys->seek(fh, s, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 0 */
  if (sys->read(fh, &buf[0], chmhs0_SIZEOF) != chmhs0_SIZEOF) {
    return MSPACK_ERR_READ;
  }
  if (read_off64(&ci->length, &buf[chmhs0_FileLen], sys, fh)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 1 */
  if (sys->seek(fh, ci->dir_offset, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 1 */
  if (sys->read(fh, &buf[0], chmhs1_SIZEOF) != chmhs1_SIZEOF) {
    return MSPACK_ERR_READ;
  }
  ci->dir_offset = sys->tell(fh);
  ci->chunk_size = EndGetI32(&buf[chmhs1_ChunkSize]);
  ci->density = EndGetI32(&buf[chmhs1_Density]);
  ci->depth = EndGetI32(&buf[chmhs1_Depth]);
  ci->index_root = EndGetI32(&buf[chmhs1_IndexRoot]);
  ci->num_chunks = EndGetI32(&buf[chmhs1_NumChunks]);
  ci->first_pmgl = EndGetI32(&buf[chmhs1_FirstPMGL]);
  ci->last_pmgl = EndGetI32(&buf[chmhs1_LastPMGL]);
  if (ci->version < 3) { /* versions before 3 don't have chmhst3_OffsetCS0 */
    ci->sec0.s = ci->dir_offset + (ci->chunk_size * ci->num_chunks);
  } /* check if content offset or file size is wrong */
  if (ci->sec0.s > ci->length) {
    D(("content section begins after file has ended"))
    return MSPACK_ERR_DATAFORMAT;
  } /* ensure there are chunks and that chunk size is
     * large enough for signature and num_entries */
  if (ci->chunk_size < (pmgl_Entries + 2)) {
    D(("chunk size not large enough")) return MSPACK_ERR_DATAFORMAT;
  }
  if (ci->num_chunks == 0) {
    D(("no chunks")) return MSPACK_ERR_DATAFORMAT;
  } /* The chunk_cache data structure is not great; large values for num_chunks
     * or num_chunks*chunk_size can exhaust all memory. Until a better chunk
     * cache is implemented, put arbitrary limits on num_chunks and chunk size.
     */
  if (ci->num_chunks > 100000) {
    D(("more than 100,000 chunks")) return MSPACK_ERR_DATAFORMAT;
  }
  if ((off_t)ci->chunk_size * (off_t)ci->num_chunks > ci->length) {
    D(("chunks larger than entire file")) return MSPACK_ERR_DATAFORMAT;
  } /* common sense checks on header section 1 fields */
  if ((ci->chunk_size & (ci->chunk_size - 1)) != 0) {
    sys->message(fh, "WARNING; chunk size is not a power of two");
  }
  if (ci->first_pmgl != 0) {
    sys->message(fh, "WARNING; first PMGL chunk is not zero");
  }
  if (ci->first_pmgl > ci->last_pmgl) {
    D(("first pmgl chunk is after last pmgl chunk"))
    return MSPACK_ERR_DATAFORMAT;
  }
  if (ci->index_root != 0xFFFFFFFF && ci->index_root >= ci->num_chunks) {
    D(("index_root outside valid range")) return MSPACK_ERR_DATAFORMAT;
  } /* if we are doing a quick read, stop here! */
  if (!entire) {
    return MSPACK_ERR_OK;
  } /* seek to the first PMGL chunk, and reduce the number of chunks to read */
  if ((sample_size = ci->first_pmgl) != 0) {
    if (sys->seek(fh, (off_t)(sample_size * ci->chunk_size),
                  MSPACK_SYS_SEEK_CUR)) {
      return MSPACK_ERR_SEEK;
    }
  }
  num_chunks = ci->last_pmgl - sample_size + 1;
  if (!(chunk = (unsigned char *)sys->alloc(sys, (size_t)ci->chunk_size))) {
    return MSPACK_ERR_NOMEMORY;
  } /* read and process all chunks from FirstPMGL to LastPMGL */
  errors = 0;
  while (num_chunks--) { /* read next chunk */
    if (sys->read(fh, chunk, (int)ci->chunk_size) != (int)ci->chunk_size) {
      sys->free(chunk);
      return MSPACK_ERR_READ;
    } /* process only directory (PMGL) chunks */
    if (EndGetI32(&chunk[pmgl_Signature]) != 0x4C474D50)
      continue;
    if (EndGetI32(&chunk[pmgl_QuickRefSize]) < 2) {
      sys->message(fh, "WARNING; PMGL quickref area is too small");
    }
    if (EndGetI32(&chunk[pmgl_QuickRefSize]) >
        ((int)ci->chunk_size - pmgl_Entries)) {
      sys->message(fh, "WARNING; PMGL quickref area is too large");
    }
    offs = &chunk[pmgl_Entries];
    swap = &chunk[ci->chunk_size - 2];
    source = EndGetI16(swap);
    while (source--) {
      READ_ENCINT(module);
      if (module > (unsigned int)(swap - offs))
        goto chunk_end;
      name = offs;
      offs += module;
      READ_ENCINT(section);
      READ_ENCINT(s);
      READ_ENCINT(length); /* ignore blank or one-char (e.g. "/") filenames we'd
                              return as blank */
      if (module < 2 || !name[0] || !name[1])
        continue; /* empty files and directory names are stored as a file entry
                   * at offset 0 with length 0. We want to keep empty files, but
                   * not directory names, which end with a "/" */
      if ((s == 0) && (length == 0)) {
        if ((module > 0) && (name[module - 1] == '/'))
          continue;
      }
      if (section > 1) {
        sys->message(fh, "invalid section number '%u'.", section);
        continue;
      }
      if (!(section_name = (struct mschmd_file *)sys->alloc(
                sys, sizeof(struct mschmd_file) + module + 1))) {
        sys->free(chunk);
        return MSPACK_ERR_NOMEMORY;
      }
      section_name->next = NULL;
      section_name->filename = (char *)&section_name[1];
      section_name->section =
          ((section == 0) ? (struct mschmd_section *)(&ci->sec0)
                          : (struct mschmd_section *)(&ci->sec1));
      section_name->s = s;
      section_name->length = length;
      sys->copy(name, section_name->filename, (size_t)module);
      section_name->filename[module] = '\0';
      if (name[0] == ':' && name[1] == ':') { /* system file */
        if (mspack_memcmp(&name[2], &content_name[2], 31L) == 0) {
          if (mspack_memcmp(&name[33], &content_name[33], 8L) == 0) {
            ci->sec1.content = section_name;
          } else if (mspack_memcmp(&name[33], &control_name[33], 11L) == 0) {
            ci->sec1.scene = section_name;
          } else if (mspack_memcmp(&name[33], &spaninfo_name[33], 8L) == 0) {
            ci->sec1.dest = section_name;
          } else if (mspack_memcmp(&name[33], &rtable_name[33], 72L) == 0) {
            ci->sec1.rtable = section_name;
          }
        }
        section_name->next = ci->sysfiles;
        ci->sysfiles = section_name;
      } else { /* normal file */
        if (net)
          net->next = section_name;
        else
          ci->files = section_name;
        net = section_name;
      }
    } /* this is reached either when num_entries runs out, or if
       * reading data from the chunk reached a premature end of chunk */
  chunk_end:
    if (source >= 0) {
      D(("chunk ended before all entries could be read")) errors++;
    }
  }
  sys->free(chunk);
  return (errors > 0) ? MSPACK_ERR_DATAFORMAT : MSPACK_ERR_OK;
}