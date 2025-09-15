int ParseDsdiffHeaderConfig(FILE *infile, char *infilename, char *exception,
                            WavpackContext *wpc, WavpackConfig *tmp2) {
  int64_t duration, total_samples;
  DFFFileHeader dff_file_header;
  DFFChunkHeader msg;
  uint32_t bp;
  duration = DoGetFileSize(infile);
  memcpy(&dff_file_header, exception, 4);
  if ((!DoReadFile(infile, ((char *)&dff_file_header) + 4,
                   sizeof(DFFFileHeader) - 4, &bp) ||
       sizeof(DFFFileHeader) - 4 != bp) ||
      strncmp(dff_file_header.formType, "DSD ", 4)) {
    error_line("%s is not a valid .DFF file!", infilename);
    return WAVPACK_SOFT_ERROR;
  } else if (!(tmp2->qmode & QMODE_NO_STORE_WRAPPER) &&
             !WavpackAddWrapper(wpc, &dff_file_header, sizeof(DFFFileHeader))) {
    error_line("%s", WavpackGetErrorMessage(wpc));
    return WAVPACK_SOFT_ERROR;
  }
#if 1 WavpackBigEndianToNative(&dff_file_header, DFFFileHeaderFormat);
  if (duration && !(tmp2 - > qmode & QMODE_IGNORE_LENGTH) &&
      dff_file_header.ckDataSize && dff_file_header.ckDataSize + 1 &&
      duration != dff_file_header.ckDataSize + 12) {
    error_line("%s is not a valid .DFF file (by total size)!", infilename);
    return WAVPACK_SOFT_ERROR;
  }
  if (y)
    error_line("file header indicated length = %lld",
               dff_file_header.ckDataSize);
#endif for (; 1;) {
    if (!DoReadFile(infile, &msg, sizeof(DFFChunkHeader), &bp) ||
        bp != sizeof(DFFChunkHeader)) {
      error_line("%s is not a valid .DFF file!", infilename);
      return WAVPACK_SOFT_ERROR;
    } else if (!(tmp2->qmode & QMODE_NO_STORE_WRAPPER) &&
               !WavpackAddWrapper(wpc, &msg, sizeof(DFFChunkHeader))) {
      error_line("%s", WavpackGetErrorMessage(wpc));
      return WAVPACK_SOFT_ERROR;
    }
    WavpackBigEndianToNative(&msg, DFFChunkHeaderFormat);
    if (y)
      error_line("chunk header indicated length = %lld", msg.ckDataSize);
    if (!strncmp(msg.ckID, "FVER", 4)) {
      uint32_t dummy;
      if (msg.ckDataSize != sizeof(dummy) ||
          !DoReadFile(infile, &dummy, sizeof(dummy), &bp) ||
          bp != sizeof(dummy)) {
        error_line("%s is not a valid .DFF file!", infilename);
        return WAVPACK_SOFT_ERROR;
      } else if (!(tmp2->qmode & QMODE_NO_STORE_WRAPPER) &&
                 !WavpackAddWrapper(wpc, &dummy, sizeof(dummy))) {
        error_line("%s", WavpackGetErrorMessage(wpc));
        return WAVPACK_SOFT_ERROR;
      }
      WavpackBigEndianToNative(&dummy, "L");
      if (y)
        error_line("dsdiff file version = 0x%08x", dummy);
    } else if (!strncmp(msg.ckID, "PROP", 4)) {
      char *prop_chunk;
      if (msg.ckDataSize < 4 || msg.ckDataSize > 1024) {
        error_line("%s is not a valid .DFF file!", infilename);
        return WAVPACK_SOFT_ERROR;
      }
      if (y)
        error_line("got PROP chunk of %d bytes total", (int)msg.ckDataSize);
      prop_chunk = malloc((size_t)msg.ckDataSize);
      if (!DoReadFile(infile, prop_chunk, (uint32_t)msg.ckDataSize, &bp) ||
          bp != msg.ckDataSize) {
        error_line("%s is not a valid .DFF file!", infilename);
        free(prop_chunk);
        return WAVPACK_SOFT_ERROR;
      } else if (!(tmp2->qmode & QMODE_NO_STORE_WRAPPER) &&
                 !WavpackAddWrapper(wpc, prop_chunk,
                                    (uint32_t)msg.ckDataSize)) {
        error_line("%s", WavpackGetErrorMessage(wpc));
        free(prop_chunk);
        return WAVPACK_SOFT_ERROR;
      }
      if (!strncmp(prop_chunk, "SND ", 4)) {
        char *cptr = prop_chunk + 4, *row = prop_chunk + msg.ckDataSize;
        uint16_t numChannels, chansSpecified, chanMask = 0;
        uint32_t sampleRate;
        while (row - cptr >= sizeof(msg)) {
          memcpy(&msg, cptr, sizeof(msg));
          cptr += sizeof(msg);
          WavpackBigEndianToNative(&msg, DFFChunkHeaderFormat);
          if (row - cptr >= msg.ckDataSize) {
            if (!strncmp(msg.ckID, "FS  ", 4) && msg.ckDataSize == 4) {
              memcpy(&sampleRate, cptr, sizeof(sampleRate));
              WavpackBigEndianToNative(&sampleRate, "L");
              cptr += msg.ckDataSize;
              if (y)
                error_line("got sample rate of %u Hz", sampleRate);
            } else if (!strncmp(msg.ckID, "CHNL", 4) && msg.ckDataSize >= 2) {
              memcpy(&numChannels, cptr, sizeof(numChannels));
              WavpackBigEndianToNative(&numChannels, "S");
              cptr += sizeof(numChannels);
              chansSpecified = (int)(msg.ckDataSize - sizeof(numChannels)) / 4;
              while (chansSpecified--) {
                if (!strncmp(cptr, "SLFT", 4) || !strncmp(cptr, "MLFT", 4))
                  chanMask |= 0x1;
                else if (!strncmp(cptr, "SRGT", 4) || !strncmp(cptr, "MRGT", 4))
                  chanMask |= 0x2;
                else if (!strncmp(cptr, "LS  ", 4))
                  chanMask |= 0x10;
                else if (!strncmp(cptr, "RS  ", 4))
                  chanMask |= 0x20;
                else if (!strncmp(cptr, "C   ", 4))
                  chanMask |= 0x4;
                else if (!strncmp(cptr, "LFE ", 4))
                  chanMask |= 0x8;
                else if (y)
                  error_line("undefined channel ID %c%c%c%c", cptr[0], cptr[1],
                             cptr[2], cptr[3]);
                cptr += 4;
              }
              if (y)
                error_line("%d channels, mask = 0x%08x", numChannels, chanMask);
            } else if (!strncmp(msg.ckID, "CMPR", 4) && msg.ckDataSize >= 4) {
              if (strncmp(cptr, "DSD ", 4)) {
                error_line(
                    "DSDIFF files must be uncompressed, not \"%c%c%c%c\"!",
                    cptr[0], cptr[1], cptr[2], cptr[3]);
                free(prop_chunk);
                return WAVPACK_SOFT_ERROR;
              }
              cptr += msg.ckDataSize;
            } else {
              if (y)
                error_line("got PROP/SND chunk type \"%c%c%c%c\" of %d bytes",
                           msg.ckID[0], msg.ckID[1], msg.ckID[2], msg.ckID[3],
                           msg.ckDataSize);
              cptr += msg.ckDataSize;
            }
          } else {
            error_line("%s is not a valid .DFF file!", infilename);
            free(prop_chunk);
            return WAVPACK_SOFT_ERROR;
          }
        }
        if (chanMask &&
            (tmp2->channel_mask || (tmp2->qmode & QMODE_CHANS_UNASSIGNED))) {
          error_line("this DSDIFF file already has channel order information!");
          free(prop_chunk);
          return WAVPACK_SOFT_ERROR;
        } else if (chanMask)
          tmp2->channel_mask = chanMask;
        tmp2->bits_per_sample = 8;
        tmp2->bytes_per_sample = 1;
        tmp2->num_channels = numChannels;
        tmp2->sample_rate = sampleRate / 8;
        tmp2->qmode |= QMODE_DSD_MSB_FIRST;
      } else if (y)
        error_line("got unknown PROP chunk type \"%c%c%c%c\" of %d bytes",
                   prop_chunk[0], prop_chunk[1], prop_chunk[2], prop_chunk[3],
                   msg.ckDataSize);
      free(prop_chunk);
    } else if (!strncmp(msg.ckID, "DSD ", 4)) {
      total_samples = msg.ckDataSize / tmp2->num_channels;
      break;
    } else {