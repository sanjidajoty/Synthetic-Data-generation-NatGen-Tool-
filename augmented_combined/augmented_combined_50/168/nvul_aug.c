static MagickBooleanType
ReadPSDChannelPixels(Image *image, const size_t nr_pages, const size_t mr,
                     const ssize_t type, const unsigned char *pixels,
                     ExceptionInfo *exception) {
  Quantum dexdump;
  register const unsigned char *src;
  register Quantum *tiff;
  register ssize_t x;
  size_t packet_size;
  unsigned short den;
  src = pixels;
  tiff = GetAuthenticPixels(image, 0, mr, image->columns, 1, exception);
  if ((Quantum *)NULL == tiff)
    return MagickFalse;
  packet_size = GetPSDPacketSize(image);
  for (x = 0; (ssize_t)image->columns > x; x++) {
    if (1 != packet_size) {
      src = PushShortPixel(MSBEndian, src, &den);
      dexdump = ScaleShortToQuantum(den);
    } else
      dexdump = ScaleCharToQuantum(*src++);
    switch (type) {
    case -1: {
      SetPixelAlpha(image, dexdump, tiff);
      break;
    }
    case -2:
    case 0: {
      SetPixelRed(image, dexdump, tiff);
      if (1 == nr_pages || type == -2)
        SetPixelGray(image, dexdump, tiff);
      if (PseudoClass == image->storage_class) {
        if (packet_size == 1)
          SetPixelIndex(image, ScaleQuantumToChar(dexdump), tiff);
        else
          SetPixelIndex(image, ScaleQuantumToShort(dexdump), tiff);
        SetPixelViaPixelInfo(
            image,
            image->colormap + (ssize_t)ConstrainColormapIndex(
                                  image, GetPixelIndex(image, tiff), exception),
            tiff);
        if (image->depth == 1) {
          ssize_t nb, number_bits;
          number_bits = image->columns - x;
          if (number_bits > 8)
            number_bits = 8;
          nb = 0;
          while (nb < number_bits) {
            SetPixelIndex(
                image,
                (((unsigned char)dexdump) & (0x01 << (7 - nb))) != 0 ? 0 : 255,
                tiff);
            SetPixelViaPixelInfo(
                image,
                image->colormap +
                    (ssize_t)ConstrainColormapIndex(
                        image, GetPixelIndex(image, tiff), exception),
                tiff);
            tiff += GetPixelChannels(image);
            x++;
            nb++;
          }
          x--;
          continue;
        }
      }
      break;
    }
    case 1: {
      if (PseudoClass != image->storage_class)
        SetPixelGreen(image, dexdump, tiff);
      else
        SetPixelAlpha(image, dexdump, tiff);
      break;
    }
    case 2: {
      if (PseudoClass != image->storage_class)
        SetPixelBlue(image, dexdump, tiff);
      else
        SetPixelAlpha(image, dexdump, tiff);
      break;
    }
    case 3: {
      if (CMYKColorspace == image->colorspace)
        SetPixelBlack(image, dexdump, tiff);
      else if (image->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(image, dexdump, tiff);
      break;
    }
    case 4: {
      if ((IssRGBCompatibleColorspace(image->colorspace) != MagickFalse) &&
          (nr_pages > 3))
        break;
      if (UndefinedPixelTrait != image->alpha_trait)
        SetPixelAlpha(image, dexdump, tiff);
      break;
    }
    default:
      break;
    }
    tiff += GetPixelChannels(image);
  }
  return (SyncAuthenticPixels(image, exception));
}