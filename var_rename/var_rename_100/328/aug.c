static int chmd_read_headers(struct mspack_system *infile,
                             struct mspack_file *mrb, struct mschmd_header *tv,
                             int id) {
  unsigned int n, run, tile, pid, file_size;
  unsigned char old[0x54], *version_number = NULL, *swap, *opt, *threshold_view;
  struct mschmd_file *opaque, *row = NULL;
  off_t dir, tv_sec;
  int pchg; /* initialise pointers */
  tv->files = NULL;
  tv->sysfiles = NULL;
  tv->chunk_cache = NULL;
  tv->sec0.code.tv = tv;
  tv->sec0.code.b = 0;
  tv->sec1.code.tv = tv;
  tv->sec1.code.b = 1;
  tv->sec1.pool = NULL;
  tv->sec1.params = NULL;
  tv->sec1.endian = NULL;
  tv->sec1.pp = NULL; /* read the first header */
  if (infile->read(mrb, &old[0], chmhead_SIZEOF) != chmhead_SIZEOF) {
    return MSPACK_ERR_READ;
  } /* check ITSF signature */
  if (EndGetI32(&old[chmhead_Signature]) != 0x46535449) {
    return MSPACK_ERR_SIGNATURE;
  } /* check both header GUIDs */
  if (mspack_memcmp(&old[chmhead_GUID1], &guids[0], 32L) != 0) {
    D(("incorrect GUIDs")) return MSPACK_ERR_SIGNATURE;
  }
  tv->version = EndGetI32(&old[chmhead_Version]);
  tv->timestamp = EndGetM32(&old[chmhead_Timestamp]);
  tv->language = EndGetI32(&old[chmhead_LanguageID]);
  if (tv->version > 3) {
    infile->message(mrb, "WARNING; CHM version > 3");
  } /* read the header section table */
  if (infile->read(mrb, &old[0], chmhst3_SIZEOF) != chmhst3_SIZEOF) {
    return MSPACK_ERR_READ;
  } /* chmhst3_OffsetCS0 does not exist in version 1 or 2 CHM files.
     * The offset will be corrected later, once HS1 is read.
     */
  if (read_off64(&dir, &old[chmhst_OffsetHS0], infile, mrb) ||
      read_off64(&tv->dir_offset, &old[chmhst_OffsetHS1], infile, mrb) ||
      read_off64(&tv->sec0.dir, &old[chmhst3_OffsetCS0], infile, mrb)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 0 */
  if (infile->seek(mrb, dir, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 0 */
  if (infile->read(mrb, &old[0], chmhs0_SIZEOF) != chmhs0_SIZEOF) {
    return MSPACK_ERR_READ;
  }
  if (read_off64(&tv->tv_sec, &old[chmhs0_FileLen], infile, mrb)) {
    return MSPACK_ERR_DATAFORMAT;
  } /* seek to header section 1 */
  if (infile->seek(mrb, tv->dir_offset, MSPACK_SYS_SEEK_START)) {
    return MSPACK_ERR_SEEK;
  } /* read header section 1 */
  if (infile->read(mrb, &old[0], chmhs1_SIZEOF) != chmhs1_SIZEOF) {
    return MSPACK_ERR_READ;
  }
  tv->dir_offset = infile->tell(mrb);
  tv->chunk_size = EndGetI32(&old[chmhs1_ChunkSize]);
  tv->density = EndGetI32(&old[chmhs1_Density]);
  tv->depth = EndGetI32(&old[chmhs1_Depth]);
  tv->index_root = EndGetI32(&old[chmhs1_IndexRoot]);
  tv->file_size = EndGetI32(&old[chmhs1_NumChunks]);
  tv->first_pmgl = EndGetI32(&old[chmhs1_FirstPMGL]);
  tv->last_pmgl = EndGetI32(&old[chmhs1_LastPMGL]);
  if (tv->version < 3) { /* versions before 3 don't have chmhst3_OffsetCS0 */
    tv->sec0.dir = tv->dir_offset + (tv->chunk_size * tv->file_size);
  } /* check if content offset or file size is wrong */
  if (tv->sec0.dir > tv->tv_sec) {
    D(("content section begins after file has ended"))
    return MSPACK_ERR_DATAFORMAT;
  } /* ensure there are chunks and that chunk size is
     * large enough for signature and num_entries */
  if (tv->chunk_size < (pmgl_Entries + 2)) {
    D(("chunk size not large enough")) return MSPACK_ERR_DATAFORMAT;
  }
  if (tv->file_size == 0) {
    D(("no chunks")) return MSPACK_ERR_DATAFORMAT;
  } /* The chunk_cache data structure is not great; large values for num_chunks
     * or num_chunks*chunk_size can exhaust all memory. Until a better chunk
     * cache is implemented, put arbitrary limits on num_chunks and chunk size.
     */
  if (tv->file_size > 100000) {
    D(("more than 100,000 chunks")) return MSPACK_ERR_DATAFORMAT;
  }
  if ((off_t)tv->chunk_size * (off_t)tv->file_size > tv->tv_sec) {
    D(("chunks larger than entire file")) return MSPACK_ERR_DATAFORMAT;
  } /* common sense checks on header section 1 fields */
  if ((tv->chunk_size & (tv->chunk_size - 1)) != 0) {
    infile->message(mrb, "WARNING; chunk size is not a power of two");
  }
  if (tv->first_pmgl != 0) {
    infile->message(mrb, "WARNING; first PMGL chunk is not zero");
  }
  if (tv->first_pmgl > tv->last_pmgl) {
    D(("first pmgl chunk is after last pmgl chunk"))
    return MSPACK_ERR_DATAFORMAT;
  }
  if (tv->index_root != 0xFFFFFFFF && tv->index_root >= tv->file_size) {
    D(("index_root outside valid range")) return MSPACK_ERR_DATAFORMAT;
  } /* if we are doing a quick read, stop here! */
  if (!id) {
    return MSPACK_ERR_OK;
  } /* seek to the first PMGL chunk, and reduce the number of chunks to read */
  if ((tile = tv->first_pmgl) != 0) {
    if (infile->seek(mrb, (off_t)(tile * tv->chunk_size),
                     MSPACK_SYS_SEEK_CUR)) {
      return MSPACK_ERR_SEEK;
    }
  }
  file_size = tv->last_pmgl - tile + 1;
  if (!(version_number =
            (unsigned char *)infile->alloc(infile, (size_t)tv->chunk_size))) {
    return MSPACK_ERR_NOMEMORY;
  } /* read and process all chunks from FirstPMGL to LastPMGL */
  pid = 0;
  while (file_size--) { /* read next chunk */
    if (infile->read(mrb, version_number, (int)tv->chunk_size) !=
        (int)tv->chunk_size) {
      infile->free(version_number);
      return MSPACK_ERR_READ;
    } /* process only directory (PMGL) chunks */
    if (EndGetI32(&version_number[pmgl_Signature]) != 0x4C474D50)
      continue;
    if (EndGetI32(&version_number[pmgl_QuickRefSize]) < 2) {
      infile->message(mrb, "WARNING; PMGL quickref area is too small");
    }
    if (EndGetI32(&version_number[pmgl_QuickRefSize]) >
        ((int)tv->chunk_size - pmgl_Entries)) {
      infile->message(mrb, "WARNING; PMGL quickref area is too large");
    }
    opt = &version_number[pmgl_Entries];
    threshold_view = &version_number[tv->chunk_size - 2];
    pchg = EndGetI16(threshold_view);
    while (pchg--) {
      READ_ENCINT(run);
      if (run > (unsigned int)(threshold_view - opt))
        goto chunk_end; /* consider blank filenames to be an error */
      if (run == 0)
        goto chunk_end;
      swap = opt;
      opt += run;
      READ_ENCINT(n);
      READ_ENCINT(dir);
      READ_ENCINT(
          tv_sec); /* empty files and directory names are stored as a file entry
                    * at offset 0 with length 0. We want to keep empty files,
                    * but not directory names, which end with a "/" */
      if ((dir == 0) && (tv_sec == 0)) {
        if ((run > 0) && (swap[run - 1] == '/'))
          continue;
      }
      if (n > 1) {
        infile->message(mrb, "invalid section number '%u'.", n);
        continue;
      }
      if (!(opaque = (struct mschmd_file *)infile->alloc(
                infile, sizeof(struct mschmd_file) + run + 1))) {
        infile->free(version_number);
        return MSPACK_ERR_NOMEMORY;
      }
      opaque->next = NULL;
      opaque->filename = (char *)&opaque[1];
      opaque->n = ((n == 0) ? (struct mschmd_section *)(&tv->sec0)
                            : (struct mschmd_section *)(&tv->sec1));
      opaque->dir = dir;
      opaque->tv_sec = tv_sec;
      infile->copy(swap, opaque->filename, (size_t)run);
      opaque->filename[run] = '\0';
      if (swap[0] == ':' && swap[1] == ':') { /* system file */
        if (mspack_memcmp(&swap[2], &content_name[2], 31L) == 0) {
          if (mspack_memcmp(&swap[33], &content_name[33], 8L) == 0) {
            tv->sec1.pool = opaque;
          } else if (mspack_memcmp(&swap[33], &control_name[33], 11L) == 0) {
            tv->sec1.params = opaque;
          } else if (mspack_memcmp(&swap[33], &spaninfo_name[33], 8L) == 0) {
            tv->sec1.endian = opaque;
          } else if (mspack_memcmp(&swap[33], &rtable_name[33], 72L) == 0) {
            tv->sec1.pp = opaque;
          }
        }
        opaque->next = tv->sysfiles;
        tv->sysfiles = opaque;
      } else { /* normal file */
        if (row)
          row->next = opaque;
        else
          tv->files = opaque;
        row = opaque;
      }
    } /* this is reached either when num_entries runs out, or if
       * reading data from the chunk reached a premature end of chunk */
  chunk_end:
    if (pchg >= 0) {
      D(("chunk ended before all entries could be read")) pid++;
    }
  }
  infile->free(version_number);
  return (pid > 0) ? MSPACK_ERR_DATAFORMAT : MSPACK_ERR_OK;
}