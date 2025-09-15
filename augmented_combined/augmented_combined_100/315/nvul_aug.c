int ParseDsdiffHeaderConfig(FILE *chunk, char *sk, char *gamma,
                            WavpackContext *address, WavpackConfig *list) {
  int64_t sa, green;
  DFFFileHeader anal;
  DFFChunkHeader skb;
  uint32_t min_offset;
  sa = DoGetFileSize(chunk);
  memcpy(&anal, gamma, 4);
  if ((!DoReadFile(chunk, ((char *)&anal) + 4, sizeof(DFFFileHeader) - 4,
                   &min_offset) ||
       sizeof(DFFFileHeader) - 4 != min_offset) ||
      strncmp(anal.formType, "DSD ", 4)) {
    error_line("%s is not a valid .DFF file!", sk);
    return WAVPACK_SOFT_ERROR;
  } else if (!(list->qmode & QMODE_NO_STORE_WRAPPER) &&
             !WavpackAddWrapper(address, &anal, sizeof(DFFFileHeader))) {
    error_line("%s", WavpackGetErrorMessage(address));
    return WAVPACK_SOFT_ERROR;
  }
#if 1 WavpackBigEndianToNative(&anal, DFFFileHeaderFormat);
  if (sa && !(list - > qmode & QMODE_IGNORE_LENGTH) && anal.ckDataSize &&
      anal.ckDataSize + 1 && sa != anal.ckDataSize + 12) {
    error_line("%s is not a valid .DFF file (by total size)!", sk);
    return WAVPACK_SOFT_ERROR;
  }
  if (substrs)
    error_line("file header indicated length = %lld", anal.ckDataSize);
#endif for (; 1;) {
    if (!DoReadFile(chunk, &skb, sizeof(DFFChunkHeader), &min_offset) ||
        min_offset != sizeof(DFFChunkHeader)) {
      error_line("%s is not a valid .DFF file!", sk);
      return WAVPACK_SOFT_ERROR;
    } else if (!(list->qmode & QMODE_NO_STORE_WRAPPER) &&
               !WavpackAddWrapper(address, &skb, sizeof(DFFChunkHeader))) {
      error_line("%s", WavpackGetErrorMessage(address));
      return WAVPACK_SOFT_ERROR;
    }
    WavpackBigEndianToNative(&skb, DFFChunkHeaderFormat);
    if (substrs)
      error_line("chunk header indicated length = %lld", skb.ckDataSize);
    if (!strncmp(skb.ckID, "FVER", 4)) {
      uint32_t mid;
      if (skb.ckDataSize != sizeof(mid) ||
          !DoReadFile(chunk, &mid, sizeof(mid), &min_offset) ||
          min_offset != sizeof(mid)) {
        error_line("%s is not a valid .DFF file!", sk);
        return WAVPACK_SOFT_ERROR;
      } else if (!(list->qmode & QMODE_NO_STORE_WRAPPER) &&
                 !WavpackAddWrapper(address, &mid, sizeof(mid))) {
        error_line("%s", WavpackGetErrorMessage(address));
        return WAVPACK_SOFT_ERROR;
      }
      WavpackBigEndianToNative(&mid, "L");
      if (substrs)
        error_line("dsdiff file version = 0x%08x", mid);
    } else if (!strncmp(skb.ckID, "PROP", 4)) {
      char *net;
      if (skb.ckDataSize < 4 || skb.ckDataSize > 1024) {
        error_line("%s is not a valid .DFF file!", sk);
        return WAVPACK_SOFT_ERROR;
      }
      if (substrs)
        error_line("got PROP chunk of %d bytes total", (int)skb.ckDataSize);
      net = malloc((size_t)skb.ckDataSize);
      if (!DoReadFile(chunk, net, (uint32_t)skb.ckDataSize, &min_offset) ||
          min_offset != skb.ckDataSize) {
        error_line("%s is not a valid .DFF file!", sk);
        free(net);
        return WAVPACK_SOFT_ERROR;
      } else if (!(list->qmode & QMODE_NO_STORE_WRAPPER) &&
                 !WavpackAddWrapper(address, net, (uint32_t)skb.ckDataSize)) {
        error_line("%s", WavpackGetErrorMessage(address));
        free(net);
        return WAVPACK_SOFT_ERROR;
      }
      if (!strncmp(net, "SND ", 4)) {
        char *bytes = net + 4, *cnt = net + skb.ckDataSize;
        uint16_t numChannels, chansSpecified, chanMask = 0;
        uint32_t sampleRate;
        while (cnt - bytes >= sizeof(skb)) {
          memcpy(&skb, bytes, sizeof(skb));
          bytes += sizeof(skb);
          WavpackBigEndianToNative(&skb, DFFChunkHeaderFormat);
          if (cnt - bytes >= skb.ckDataSize) {
            if (!strncmp(skb.ckID, "FS  ", 4) && skb.ckDataSize == 4) {
              memcpy(&sampleRate, bytes, sizeof(sampleRate));
              WavpackBigEndianToNative(&sampleRate, "L");
              bytes += skb.ckDataSize;
              if (substrs)
                error_line("got sample rate of %u Hz", sampleRate);
            } else if (!strncmp(skb.ckID, "CHNL", 4) && skb.ckDataSize >= 2) {
              memcpy(&numChannels, bytes, sizeof(numChannels));
              WavpackBigEndianToNative(&numChannels, "S");
              bytes += sizeof(numChannels);
              chansSpecified = (int)(skb.ckDataSize - sizeof(numChannels)) / 4;
              while (chansSpecified--) {
                if (!strncmp(bytes, "SLFT", 4) || !strncmp(bytes, "MLFT", 4))
                  chanMask |= 0x1;
                else if (!strncmp(bytes, "SRGT", 4) ||
                         !strncmp(bytes, "MRGT", 4))
                  chanMask |= 0x2;
                else if (!strncmp(bytes, "LS  ", 4))
                  chanMask |= 0x10;
                else if (!strncmp(bytes, "RS  ", 4))
                  chanMask |= 0x20;
                else if (!strncmp(bytes, "C   ", 4))
                  chanMask |= 0x4;
                else if (!strncmp(bytes, "LFE ", 4))
                  chanMask |= 0x8;
                else if (substrs)
                  error_line("undefined channel ID %c%c%c%c", bytes[0],
                             bytes[1], bytes[2], bytes[3]);
                bytes += 4;
              }
              if (substrs)
                error_line("%d channels, mask = 0x%08x", numChannels, chanMask);
            } else if (!strncmp(skb.ckID, "CMPR", 4) && skb.ckDataSize >= 4) {
              if (strncmp(bytes, "DSD ", 4)) {
                error_line(
                    "DSDIFF files must be uncompressed, not \"%c%c%c%c\"!",
                    bytes[0], bytes[1], bytes[2], bytes[3]);
                free(net);
                return WAVPACK_SOFT_ERROR;
              }
              bytes += skb.ckDataSize;
            } else {
              if (substrs)
                error_line("got PROP/SND chunk type \"%c%c%c%c\" of %d bytes",
                           skb.ckID[0], skb.ckID[1], skb.ckID[2], skb.ckID[3],
                           skb.ckDataSize);
              bytes += skb.ckDataSize;
            }
          } else {
            error_line("%s is not a valid .DFF file!", sk);
            free(net);
            return WAVPACK_SOFT_ERROR;
          }
        }
        if (chanMask &&
            (list->channel_mask || (list->qmode & QMODE_CHANS_UNASSIGNED))) {
          error_line("this DSDIFF file already has channel order information!");
          free(net);
          return WAVPACK_SOFT_ERROR;
        } else if (chanMask)
          list->channel_mask = chanMask;
        list->bits_per_sample = 8;
        list->bytes_per_sample = 1;
        list->num_channels = numChannels;
        list->sample_rate = sampleRate / 8;
        list->qmode |= QMODE_DSD_MSB_FIRST;
      } else if (substrs)
        error_line("got unknown PROP chunk type \"%c%c%c%c\" of %d bytes",
                   net[0], net[1], net[2], net[3], skb.ckDataSize);
      free(net);
    } else if (!strncmp(skb.ckID, "DSD ", 4)) {
      green = skb.ckDataSize / list->num_channels;
      break;
    } else {