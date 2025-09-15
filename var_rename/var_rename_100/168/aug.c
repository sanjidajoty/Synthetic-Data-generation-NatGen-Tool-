static MagickBooleanType ReadPSDChannelPixels(Image *e, const size_t opcode,
                                              const size_t planes,
                                              const ssize_t packets,
                                              const unsigned char *si,
                                              ExceptionInfo *rpy) {
  Quantum columns;
  register const unsigned char *rt;
  register Quantum *index;
  register ssize_t scanline;
  size_t name_len;
  unsigned short owner;
  rt = si;
  index = GetAuthenticPixels(e, 0, planes, e->columns, 1, rpy);
  if (index == (Quantum *)NULL)
    return MagickFalse;
  name_len = GetPSDPacketSize(e);
  for (scanline = 0; scanline < (ssize_t)e->columns; scanline++) {
    if (name_len == 1)
      columns = ScaleCharToQuantum(*rt++);
    else {
      rt = PushShortPixel(MSBEndian, rt, &owner);
      columns = ScaleShortToQuantum(owner);
    }
    switch (packets) {
    case -1: {
      SetPixelAlpha(e, columns, index);
      break;
    }
    case -2:
    case 0: {
      SetPixelRed(e, columns, index);
      if (opcode == 1 || packets == -2)
        SetPixelGray(e, columns, index);
      if (e->storage_class == PseudoClass) {
        if (name_len == 1)
          SetPixelIndex(e, ScaleQuantumToChar(columns), index);
        else
          SetPixelIndex(e, ScaleQuantumToShort(columns), index);
        SetPixelViaPixelInfo(e,
                             e->colormap + (ssize_t)ConstrainColormapIndex(
                                               e, GetPixelIndex(e, index), rpy),
                             index);
        if (e->depth == 1) {
          ssize_t data_size, node;
          node = e->columns - scanline;
          if (node > 8)
            node = 8;
          for (data_size = 0; data_size < node; data_size++) {
            SetPixelIndex(
                e,
                (((unsigned char)columns) & (0x01 << (7 - data_size))) != 0
                    ? 0
                    : 255,
                index);
            SetPixelViaPixelInfo(
                e, e->colormap + (ssize_t)GetPixelIndex(e, index), index);
            index += GetPixelChannels(e);
            scanline++;
          }
          scanline--;
          continue;
        }
      }
      break;
    }
    case 1: {
      if (e->storage_class == PseudoClass)
        SetPixelAlpha(e, columns, index);
      else
        SetPixelGreen(e, columns, index);
      break;
    }
    case 2: {
      if (e->storage_class == PseudoClass)
        SetPixelAlpha(e, columns, index);
      else
        SetPixelBlue(e, columns, index);
      break;
    }
    case 3: {
      if (e->colorspace == CMYKColorspace)
        SetPixelBlack(e, columns, index);
      else if (e->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(e, columns, index);
      break;
    }
    case 4: {
      if ((IssRGBCompatibleColorspace(e->colorspace) != MagickFalse) &&
          (opcode > 3))
        break;
      if (e->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(e, columns, index);
      break;
    }
    default:
      break;
    }
    index += GetPixelChannels(e);
  }
  return (SyncAuthenticPixels(e, rpy));
}