static MagickBooleanType ReadPSDChannelPixels(Image *image, const size_t pb,
                                              const size_t row,
                                              const ssize_t type,
                                              const unsigned char *file_size,
                                              ExceptionInfo *methods) {
  Quantum pixel;
  register const unsigned char *p;
  register Quantum *args;
  register ssize_t x0;
  size_t packet_size;
  unsigned short success;
  p = file_size;
  args = GetAuthenticPixels(image, 0, row, image->columns, 1, methods);
  if ((Quantum *)NULL == args)
    return MagickFalse;
  packet_size = GetPSDPacketSize(image);
  for (x0 = 0; (ssize_t)image->columns > x0; x0++) {
    if (1 != packet_size) {
      p = PushShortPixel(MSBEndian, p, &success);
      pixel = ScaleShortToQuantum(success);
    } else
      pixel = ScaleCharToQuantum(*p++);
    switch (type) {
    case -1: {
      SetPixelAlpha(image, pixel, args);
      break;
    }
    case -2:
    case 0: {
      SetPixelRed(image, pixel, args);
      if (1 == pb || type == -2)
        SetPixelGray(image, pixel, args);
      if (PseudoClass == image->storage_class) {
        if (packet_size == 1)
          SetPixelIndex(image, ScaleQuantumToChar(pixel), args);
        else
          SetPixelIndex(image, ScaleQuantumToShort(pixel), args);
        SetPixelViaPixelInfo(
            image,
            image->colormap + (ssize_t)ConstrainColormapIndex(
                                  image, GetPixelIndex(image, args), methods),
            args);
        if (image->depth == 1) {
          ssize_t zalloc, number_bits;
          number_bits = image->columns - x0;
          if (number_bits > 8)
            number_bits = 8;
          zalloc = 0;
          while (zalloc < number_bits) {
            SetPixelIndex(image,
                          (((unsigned char)pixel) & (0x01 << (7 - zalloc))) != 0
                              ? 0
                              : 255,
                          args);
            SetPixelViaPixelInfo(
                image, image->colormap + (ssize_t)GetPixelIndex(image, args),
                args);
            args += GetPixelChannels(image);
            x0++;
            zalloc++;
          }
          x0--;
          continue;
        }
      }
      break;
    }
    case 1: {
      if (PseudoClass != image->storage_class)
        SetPixelGreen(image, pixel, args);
      else
        SetPixelAlpha(image, pixel, args);
      break;
    }
    case 2: {
      if (PseudoClass != image->storage_class)
        SetPixelBlue(image, pixel, args);
      else
        SetPixelAlpha(image, pixel, args);
      break;
    }
    case 3: {
      if (CMYKColorspace == image->colorspace)
        SetPixelBlack(image, pixel, args);
      else if (image->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(image, pixel, args);
      break;
    }
    case 4: {
      if ((IssRGBCompatibleColorspace(image->colorspace) != MagickFalse) &&
          (pb > 3))
        break;
      if (UndefinedPixelTrait != image->alpha_trait)
        SetPixelAlpha(image, pixel, args);
      break;
    }
    default:
      break;
    }
    args += GetPixelChannels(image);
  }
  return (SyncAuthenticPixels(image, methods));
}