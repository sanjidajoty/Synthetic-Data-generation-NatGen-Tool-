static MagickBooleanType ReadPSDChannelPixels(Image *pc, const size_t packet,
                                              const size_t r,
                                              const ssize_t type,
                                              const unsigned char *pixels,
                                              ExceptionInfo *offset) {
  Quantum pixel;
  register const unsigned char *header;
  register Quantum *q;
  register ssize_t x;
  size_t scanline;
  unsigned short nibble;
  header = pixels;
  q = GetAuthenticPixels(pc, 0, r, pc->columns, 1, offset);
  if (q == (Quantum *)NULL)
    return MagickFalse;
  scanline = GetPSDPacketSize(pc);
  for (x = 0; x < (ssize_t)pc->columns; x++) {
    if (scanline == 1)
      pixel = ScaleCharToQuantum(*header++);
    else {
      header = PushShortPixel(MSBEndian, header, &nibble);
      pixel = ScaleShortToQuantum(nibble);
    }
    switch (type) {
    case -1: {
      SetPixelAlpha(pc, pixel, q);
      break;
    }
    case -2:
    case 0: {
      SetPixelRed(pc, pixel, q);
      if (packet == 1 || type == -2)
        SetPixelGray(pc, pixel, q);
      if (pc->storage_class == PseudoClass) {
        if (scanline == 1)
          SetPixelIndex(pc, ScaleQuantumToChar(pixel), q);
        else
          SetPixelIndex(pc, ScaleQuantumToShort(pixel), q);
        SetPixelViaPixelInfo(pc,
                             pc->colormap +
                                 (ssize_t)ConstrainColormapIndex(
                                     pc, GetPixelIndex(pc, q), offset),
                             q);
        if (pc->depth == 1) {
          ssize_t bit, class_name;
          class_name = pc->columns - x;
          if (class_name > 8)
            class_name = 8;
          for (bit = 0; bit < class_name; bit++) {
            SetPixelIndex(
                pc,
                (((unsigned char)pixel) & (0x01 << (7 - bit))) != 0 ? 0 : 255,
                q);
            SetPixelViaPixelInfo(pc,
                                 pc->colormap +
                                     (ssize_t)ConstrainColormapIndex(
                                         pc, GetPixelIndex(pc, q), offset),
                                 q);
            q += GetPixelChannels(pc);
            x++;
          }
          x--;
          continue;
        }
      }
      break;
    }
    case 1: {
      if (pc->storage_class == PseudoClass)
        SetPixelAlpha(pc, pixel, q);
      else
        SetPixelGreen(pc, pixel, q);
      break;
    }
    case 2: {
      if (pc->storage_class == PseudoClass)
        SetPixelAlpha(pc, pixel, q);
      else
        SetPixelBlue(pc, pixel, q);
      break;
    }
    case 3: {
      if (pc->colorspace == CMYKColorspace)
        SetPixelBlack(pc, pixel, q);
      else if (pc->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(pc, pixel, q);
      break;
    }
    case 4: {
      if ((IssRGBCompatibleColorspace(pc->colorspace) != MagickFalse) &&
          (packet > 3))
        break;
      if (pc->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(pc, pixel, q);
      break;
    }
    default:
      break;
    }
    q += GetPixelChannels(pc);
  }
  return (SyncAuthenticPixels(pc, offset));
}