static MagickBooleanType
ReadPSDChannelPixels(Image *image, const size_t pixel_value, const size_t row,
                     const ssize_t type, const unsigned char *pixels,
                     ExceptionInfo *exception) {
  Quantum pixel;
  register const unsigned char *d;
  register Quantum *success;
  register ssize_t uc;
  size_t packet_size;
  unsigned short pair;
  d = pixels;
  success = GetAuthenticPixels(image, 0, row, image->columns, 1, exception);
  if (success == (Quantum *)NULL)
    return MagickFalse;
  packet_size = GetPSDPacketSize(image);
  for (uc = 0; uc < (ssize_t)image->columns; uc++) {
    if (packet_size == 1)
      pixel = ScaleCharToQuantum(*d++);
    else {
      d = PushShortPixel(MSBEndian, d, &pair);
      pixel = ScaleShortToQuantum(pair);
    }
    switch (type) {
    case -1: {
      SetPixelAlpha(image, pixel, success);
      break;
    }
    case -2:
    case 0: {
      SetPixelRed(image, pixel, success);
      if (pixel_value == 1 || type == -2)
        SetPixelGray(image, pixel, success);
      if (image->storage_class == PseudoClass) {
        if (packet_size == 1)
          SetPixelIndex(image, ScaleQuantumToChar(pixel), success);
        else
          SetPixelIndex(image, ScaleQuantumToShort(pixel), success);
        SetPixelViaPixelInfo(
            image,
            image->colormap +
                (ssize_t)ConstrainColormapIndex(
                    image, GetPixelIndex(image, success), exception),
            success);
        if (image->depth == 1) {
          ssize_t t, pdev;
          pdev = image->columns - uc;
          if (pdev > 8)
            pdev = 8;
          for (t = 0; t < pdev; t++) {
            SetPixelIndex(
                image,
                (((unsigned char)pixel) & (0x01 << (7 - t))) != 0 ? 0 : 255,
                success);
            SetPixelViaPixelInfo(
                image, image->colormap + (ssize_t)GetPixelIndex(image, success),
                success);
            success += GetPixelChannels(image);
            uc++;
          }
          uc--;
          continue;
        }
      }
      break;
    }
    case 1: {
      if (image->storage_class == PseudoClass)
        SetPixelAlpha(image, pixel, success);
      else
        SetPixelGreen(image, pixel, success);
      break;
    }
    case 2: {
      if (image->storage_class == PseudoClass)
        SetPixelAlpha(image, pixel, success);
      else
        SetPixelBlue(image, pixel, success);
      break;
    }
    case 3: {
      if (image->colorspace == CMYKColorspace)
        SetPixelBlack(image, pixel, success);
      else if (image->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(image, pixel, success);
      break;
    }
    case 4: {
      if ((IssRGBCompatibleColorspace(image->colorspace) != MagickFalse) &&
          (pixel_value > 3))
        break;
      if (image->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(image, pixel, success);
      break;
    }
    default:
      break;
    }
    success += GetPixelChannels(image);
  }
  return (SyncAuthenticPixels(image, exception));
}