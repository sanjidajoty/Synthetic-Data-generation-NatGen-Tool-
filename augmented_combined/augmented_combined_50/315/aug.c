int ParseDsdiffHeaderConfig(FILE *seg, char *infilename, char *fourcc,
                            WavpackContext *bytes_per_pixel,
                            WavpackConfig *config) {
  int64_t infilesize, image_info;
  DFFFileHeader dff_file_header;
  DFFChunkHeader rlvlno;
  uint32_t max_value;
  infilesize = DoGetFileSize(seg);
  memcpy(&dff_file_header, fourcc, 4);
  if ((!DoReadFile(seg, ((char *)&dff_file_header) + 4,
                   sizeof(DFFFileHeader) - 4, &max_value) ||
       sizeof(DFFFileHeader) - 4 != max_value) ||
      strncmp(dff_file_header.formType, "DSD ", 4)) {
    error_line("%s is not a valid .DFF file!", infilename);
    return WAVPACK_SOFT_ERROR;
  } else if (!(config->qmode & QMODE_NO_STORE_WRAPPER) &&
             !WavpackAddWrapper(bytes_per_pixel, &dff_file_header,
                                sizeof(DFFFileHeader))) {
    error_line("%s", WavpackGetErrorMessage(bytes_per_pixel));
    return WAVPACK_SOFT_ERROR;
  }
#if 1 WavpackBigEndianToNative(&dff_file_header, DFFFileHeaderFormat);
  if (infilesize && !(config - > qmode & QMODE_IGNORE_LENGTH) &&
      dff_file_header.ckDataSize && dff_file_header.ckDataSize + 1 &&
      infilesize != dff_file_header.ckDataSize + 12) {
    error_line("%s is not a valid .DFF file (by total size)!", infilename);
    return WAVPACK_SOFT_ERROR;
  }
  if (exception)
    error_line("file header indicated length = %lld",
               dff_file_header.ckDataSize);
#endif for (; 1;) {
    if (!DoReadFile(seg, &rlvlno, sizeof(DFFChunkHeader), &max_value) ||
        max_value != sizeof(DFFChunkHeader)) {
      error_line("%s is not a valid .DFF file!", infilename);
      return WAVPACK_SOFT_ERROR;
    } else if (!(config->qmode & QMODE_NO_STORE_WRAPPER) &&
               !WavpackAddWrapper(bytes_per_pixel, &rlvlno,
                                  sizeof(DFFChunkHeader))) {
      error_line("%s", WavpackGetErrorMessage(bytes_per_pixel));
      return WAVPACK_SOFT_ERROR;
    }
    WavpackBigEndianToNative(&rlvlno, DFFChunkHeaderFormat);
    if (exception)
      error_line("chunk header indicated length = %lld", rlvlno.ckDataSize);
    if (!strncmp(rlvlno.ckID, "FVER", 4)) {
      uint32_t version;
      if (rlvlno.ckDataSize != sizeof(version) ||
          !DoReadFile(seg, &version, sizeof(version), &max_value) ||
          max_value != sizeof(version)) {
        error_line("%s is not a valid .DFF file!", infilename);
        return WAVPACK_SOFT_ERROR;
      } else if (!(config->qmode & QMODE_NO_STORE_WRAPPER) &&
                 !WavpackAddWrapper(bytes_per_pixel, &version,
                                    sizeof(version))) {
        error_line("%s", WavpackGetErrorMessage(bytes_per_pixel));
        return WAVPACK_SOFT_ERROR;
      }
      WavpackBigEndianToNative(&version, "L");
      if (exception)
        error_line("dsdiff file version = 0x%08x", version);
    } else if (!strncmp(rlvlno.ckID, "PROP", 4)) {
      char *insn = malloc((size_t)rlvlno.ckDataSize);
      if (!DoReadFile(seg, insn, (uint32_t)rlvlno.ckDataSize, &max_value) ||
          max_value != rlvlno.ckDataSize) {
        error_line("%s is not a valid .DFF file!", infilename);
        free(insn);
        return WAVPACK_SOFT_ERROR;
      } else if (!(config->qmode & QMODE_NO_STORE_WRAPPER) &&
                 !WavpackAddWrapper(bytes_per_pixel, insn,
                                    (uint32_t)rlvlno.ckDataSize)) {
        error_line("%s", WavpackGetErrorMessage(bytes_per_pixel));
        free(insn);
        return WAVPACK_SOFT_ERROR;
      }
      if (!strncmp(insn, "SND ", 4)) {
        char *host_call = insn + 4, *eptr = insn + rlvlno.ckDataSize;
        uint16_t numChannels, chansSpecified, chanMask = 0;
        uint32_t sampleRate;
        while (eptr - host_call >= sizeof(rlvlno)) {
          memcpy(&rlvlno, host_call, sizeof(rlvlno));
          host_call += sizeof(rlvlno);
          WavpackBigEndianToNative(&rlvlno, DFFChunkHeaderFormat);
          if (eptr - host_call >= rlvlno.ckDataSize) {
            if (!strncmp(rlvlno.ckID, "FS  ", 4) && rlvlno.ckDataSize == 4) {
              memcpy(&sampleRate, host_call, sizeof(sampleRate));
              WavpackBigEndianToNative(&sampleRate, "L");
              host_call += rlvlno.ckDataSize;
              if (exception)
                error_line("got sample rate of %u Hz", sampleRate);
            } else if (!strncmp(rlvlno.ckID, "CHNL", 4) &&
                       rlvlno.ckDataSize >= 2) {
              memcpy(&numChannels, host_call, sizeof(numChannels));
              WavpackBigEndianToNative(&numChannels, "S");
              host_call += sizeof(numChannels);
              chansSpecified =
                  (int)(rlvlno.ckDataSize - sizeof(numChannels)) / 4;
              while (chansSpecified--) {
                if (!strncmp(host_call, "SLFT", 4) ||
                    !strncmp(host_call, "MLFT", 4))
                  chanMask |= 0x1;
                else if (!strncmp(host_call, "SRGT", 4) ||
                         !strncmp(host_call, "MRGT", 4))
                  chanMask |= 0x2;
                else if (!strncmp(host_call, "LS  ", 4))
                  chanMask |= 0x10;
                else if (!strncmp(host_call, "RS  ", 4))
                  chanMask |= 0x20;
                else if (!strncmp(host_call, "C   ", 4))
                  chanMask |= 0x4;
                else if (!strncmp(host_call, "LFE ", 4))
                  chanMask |= 0x8;
                else if (exception)
                  error_line("undefined channel ID %c%c%c%c", host_call[0],
                             host_call[1], host_call[2], host_call[3]);
                host_call += 4;
              }
              if (exception)
                error_line("%d channels, mask = 0x%08x", numChannels, chanMask);
            } else if (!strncmp(rlvlno.ckID, "CMPR", 4) &&
                       rlvlno.ckDataSize >= 4) {
              if (strncmp(host_call, "DSD ", 4)) {
                error_line(
                    "DSDIFF files must be uncompressed, not \"%c%c%c%c\"!",
                    host_call[0], host_call[1], host_call[2], host_call[3]);
                free(insn);
                return WAVPACK_SOFT_ERROR;
              }
              host_call += rlvlno.ckDataSize;
            } else {
              if (exception)
                error_line("got PROP/SND chunk type \"%c%c%c%c\" of %d bytes",
                           rlvlno.ckID[0], rlvlno.ckID[1], rlvlno.ckID[2],
                           rlvlno.ckID[3], rlvlno.ckDataSize);
              host_call += rlvlno.ckDataSize;
            }
          } else {
            error_line("%s is not a valid .DFF file!", infilename);
            free(insn);
            return WAVPACK_SOFT_ERROR;
          }
        }
        if (chanMask && (config->channel_mask ||
                         (config->qmode & QMODE_CHANS_UNASSIGNED))) {
          error_line("this DSDIFF file already has channel order information!");
          free(insn);
          return WAVPACK_SOFT_ERROR;
        } else if (chanMask)
          config->channel_mask = chanMask;
        config->bits_per_sample = 8;
        config->bytes_per_sample = 1;
        config->num_channels = numChannels;
        config->sample_rate = sampleRate / 8;
        config->qmode |= QMODE_DSD_MSB_FIRST;
      } else if (exception)
        error_line("got unknown PROP chunk type \"%c%c%c%c\" of %d bytes",
                   insn[0], insn[1], insn[2], insn[3], rlvlno.ckDataSize);
      free(insn);
    } else if (!strncmp(rlvlno.ckID, "DSD ", 4)) {
      image_info = rlvlno.ckDataSize / config->num_channels;
      break;
    } else {