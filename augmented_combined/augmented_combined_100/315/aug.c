int ParseDsdiffHeaderConfig(FILE *vector, char *version, char *tmp,
                            WavpackContext *methods, WavpackConfig *plane) {
  int64_t output_len, mr;
  DFFFileHeader iter;
  DFFChunkHeader a;
  uint32_t uid;
  output_len = DoGetFileSize(vector);
  memcpy(&iter, tmp, 4);
  if ((!DoReadFile(vector, ((char *)&iter) + 4, sizeof(DFFFileHeader) - 4,
                   &uid) ||
       sizeof(DFFFileHeader) - 4 != uid) ||
      strncmp(iter.formType, "DSD ", 4)) {
    error_line("%s is not a valid .DFF file!", version);
    return WAVPACK_SOFT_ERROR;
  } else if (!(plane->qmode & QMODE_NO_STORE_WRAPPER) &&
             !WavpackAddWrapper(methods, &iter, sizeof(DFFFileHeader))) {
    error_line("%s", WavpackGetErrorMessage(methods));
    return WAVPACK_SOFT_ERROR;
  }
#if 1 WavpackBigEndianToNative(&iter, DFFFileHeaderFormat);
  if (output_len && !(plane - > qmode & QMODE_IGNORE_LENGTH) &&
      iter.ckDataSize && iter.ckDataSize + 1 &&
      output_len != iter.ckDataSize + 12) {
    error_line("%s is not a valid .DFF file (by total size)!", version);
    return WAVPACK_SOFT_ERROR;
  }
  if (rowbytes)
    error_line("file header indicated length = %lld", iter.ckDataSize);
#endif for (; 1;) {
    if (!DoReadFile(vector, &a, sizeof(DFFChunkHeader), &uid) ||
        uid != sizeof(DFFChunkHeader)) {
      error_line("%s is not a valid .DFF file!", version);
      return WAVPACK_SOFT_ERROR;
    } else if (!(plane->qmode & QMODE_NO_STORE_WRAPPER) &&
               !WavpackAddWrapper(methods, &a, sizeof(DFFChunkHeader))) {
      error_line("%s", WavpackGetErrorMessage(methods));
      return WAVPACK_SOFT_ERROR;
    }
    WavpackBigEndianToNative(&a, DFFChunkHeaderFormat);
    if (rowbytes)
      error_line("chunk header indicated length = %lld", a.ckDataSize);
    if (!strncmp(a.ckID, "FVER", 4)) {
      uint32_t minlen;
      if (a.ckDataSize != sizeof(minlen) ||
          !DoReadFile(vector, &minlen, sizeof(minlen), &uid) ||
          uid != sizeof(minlen)) {
        error_line("%s is not a valid .DFF file!", version);
        return WAVPACK_SOFT_ERROR;
      } else if (!(plane->qmode & QMODE_NO_STORE_WRAPPER) &&
                 !WavpackAddWrapper(methods, &minlen, sizeof(minlen))) {
        error_line("%s", WavpackGetErrorMessage(methods));
        return WAVPACK_SOFT_ERROR;
      }
      WavpackBigEndianToNative(&minlen, "L");
      if (rowbytes)
        error_line("dsdiff file version = 0x%08x", minlen);
    } else if (!strncmp(a.ckID, "PROP", 4)) {
      char *found = malloc((size_t)a.ckDataSize);
      if (!DoReadFile(vector, found, (uint32_t)a.ckDataSize, &uid) ||
          uid != a.ckDataSize) {
        error_line("%s is not a valid .DFF file!", version);
        free(found);
        return WAVPACK_SOFT_ERROR;
      } else if (!(plane->qmode & QMODE_NO_STORE_WRAPPER) &&
                 !WavpackAddWrapper(methods, found, (uint32_t)a.ckDataSize)) {
        error_line("%s", WavpackGetErrorMessage(methods));
        free(found);
        return WAVPACK_SOFT_ERROR;
      }
      if (!strncmp(found, "SND ", 4)) {
        char *out_size = found + 4, *width = found + a.ckDataSize;
        uint16_t numChannels, chansSpecified, chanMask = 0;
        uint32_t sampleRate;
        while (width - out_size >= sizeof(a)) {
          memcpy(&a, out_size, sizeof(a));
          out_size += sizeof(a);
          WavpackBigEndianToNative(&a, DFFChunkHeaderFormat);
          if (width - out_size >= a.ckDataSize) {
            if (!strncmp(a.ckID, "FS  ", 4) && a.ckDataSize == 4) {
              memcpy(&sampleRate, out_size, sizeof(sampleRate));
              WavpackBigEndianToNative(&sampleRate, "L");
              out_size += a.ckDataSize;
              if (rowbytes)
                error_line("got sample rate of %u Hz", sampleRate);
            } else if (!strncmp(a.ckID, "CHNL", 4) && a.ckDataSize >= 2) {
              memcpy(&numChannels, out_size, sizeof(numChannels));
              WavpackBigEndianToNative(&numChannels, "S");
              out_size += sizeof(numChannels);
              chansSpecified = (int)(a.ckDataSize - sizeof(numChannels)) / 4;
              while (chansSpecified--) {
                if (!strncmp(out_size, "SLFT", 4) ||
                    !strncmp(out_size, "MLFT", 4))
                  chanMask |= 0x1;
                else if (!strncmp(out_size, "SRGT", 4) ||
                         !strncmp(out_size, "MRGT", 4))
                  chanMask |= 0x2;
                else if (!strncmp(out_size, "LS  ", 4))
                  chanMask |= 0x10;
                else if (!strncmp(out_size, "RS  ", 4))
                  chanMask |= 0x20;
                else if (!strncmp(out_size, "C   ", 4))
                  chanMask |= 0x4;
                else if (!strncmp(out_size, "LFE ", 4))
                  chanMask |= 0x8;
                else if (rowbytes)
                  error_line("undefined channel ID %c%c%c%c", out_size[0],
                             out_size[1], out_size[2], out_size[3]);
                out_size += 4;
              }
              if (rowbytes)
                error_line("%d channels, mask = 0x%08x", numChannels, chanMask);
            } else if (!strncmp(a.ckID, "CMPR", 4) && a.ckDataSize >= 4) {
              if (strncmp(out_size, "DSD ", 4)) {
                error_line(
                    "DSDIFF files must be uncompressed, not \"%c%c%c%c\"!",
                    out_size[0], out_size[1], out_size[2], out_size[3]);
                free(found);
                return WAVPACK_SOFT_ERROR;
              }
              out_size += a.ckDataSize;
            } else {
              if (rowbytes)
                error_line("got PROP/SND chunk type \"%c%c%c%c\" of %d bytes",
                           a.ckID[0], a.ckID[1], a.ckID[2], a.ckID[3],
                           a.ckDataSize);
              out_size += a.ckDataSize;
            }
          } else {
            error_line("%s is not a valid .DFF file!", version);
            free(found);
            return WAVPACK_SOFT_ERROR;
          }
        }
        if (chanMask &&
            (plane->channel_mask || (plane->qmode & QMODE_CHANS_UNASSIGNED))) {
          error_line("this DSDIFF file already has channel order information!");
          free(found);
          return WAVPACK_SOFT_ERROR;
        } else if (chanMask)
          plane->channel_mask = chanMask;
        plane->bits_per_sample = 8;
        plane->bytes_per_sample = 1;
        plane->num_channels = numChannels;
        plane->sample_rate = sampleRate / 8;
        plane->qmode |= QMODE_DSD_MSB_FIRST;
      } else if (rowbytes)
        error_line("got unknown PROP chunk type \"%c%c%c%c\" of %d bytes",
                   found[0], found[1], found[2], found[3], a.ckDataSize);
      free(found);
    } else if (!strncmp(a.ckID, "DSD ", 4)) {
      mr = a.ckDataSize / plane->num_channels;
      break;
    } else {