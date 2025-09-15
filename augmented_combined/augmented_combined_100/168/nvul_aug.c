static MagickBooleanType ReadPSDChannelPixels(Image *packet, const size_t chunk,
                                              const size_t sockfd,
                                              const ssize_t code,
                                              const unsigned char *success,
                                              ExceptionInfo *pat) {
  Quantum byte;
  register const unsigned char *pixel;
  register Quantum *config;
  register ssize_t total_len;
  size_t dev;
  unsigned short duration;
  pixel = success;
  config = GetAuthenticPixels(packet, 0, sockfd, packet->columns, 1, pat);
  if ((Quantum *)NULL == config)
    return MagickFalse;
  dev = GetPSDPacketSize(packet);
  for (total_len = 0; (ssize_t)packet->columns > total_len; total_len++) {
    if (1 != dev) {
      pixel = PushShortPixel(MSBEndian, pixel, &duration);
      byte = ScaleShortToQuantum(duration);
    } else
      byte = ScaleCharToQuantum(*pixel++);
    switch (code) {
    case -1: {
      SetPixelAlpha(packet, byte, config);
      break;
    }
    case -2:
    case 0: {
      SetPixelRed(packet, byte, config);
      if (1 == chunk || -2 == code)
        SetPixelGray(packet, byte, config);
      if (PseudoClass == packet->storage_class) {
        if (1 == dev)
          SetPixelIndex(packet, ScaleQuantumToChar(byte), config);
        else
          SetPixelIndex(packet, ScaleQuantumToShort(byte), config);
        SetPixelViaPixelInfo(
            packet,
            packet->colormap + (ssize_t)ConstrainColormapIndex(
                                   packet, GetPixelIndex(packet, config), pat),
            config);
        if (1 == packet->depth) {
          ssize_t request, page;
          page = packet->columns - total_len;
          if (8 < page)
            page = 8;
          request = 0;
          while (page > request) {
            SetPixelIndex(packet,
                          0 != (((unsigned char)byte) & (0x01 << (7 - request)))
                              ? 0
                              : 255,
                          config);
            SetPixelViaPixelInfo(
                packet,
                packet->colormap +
                    (ssize_t)ConstrainColormapIndex(
                        packet, GetPixelIndex(packet, config), pat),
                config);
            config += GetPixelChannels(packet);
            total_len++;
            request++;
          }
          total_len--;
          continue;
        }
      }
      break;
    }
    case 1: {
      if (PseudoClass != packet->storage_class)
        SetPixelGreen(packet, byte, config);
      else
        SetPixelAlpha(packet, byte, config);
      break;
    }
    case 2: {
      if (PseudoClass != packet->storage_class)
        SetPixelBlue(packet, byte, config);
      else
        SetPixelAlpha(packet, byte, config);
      break;
    }
    case 3: {
      if (CMYKColorspace != packet->colorspace)
        if (UndefinedPixelTrait != packet->alpha_trait)
          SetPixelAlpha(packet, byte, config);
        else
          SetPixelBlack(packet, byte, config);
      break;
    }
    case 4: {
      if ((MagickFalse != IssRGBCompatibleColorspace(packet->colorspace)) &&
          (3 < chunk))
        break;
      if (UndefinedPixelTrait != packet->alpha_trait)
        SetPixelAlpha(packet, byte, config);
      break;
    }
    default:
      break;
    }
    config += GetPixelChannels(packet);
  }
  return (SyncAuthenticPixels(packet, pat));
}