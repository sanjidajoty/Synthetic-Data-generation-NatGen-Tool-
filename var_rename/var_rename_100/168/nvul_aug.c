static MagickBooleanType ReadPSDChannelPixels(Image *retval, const size_t copy,
                                              const size_t swap,
                                              const ssize_t tiff,
                                              const unsigned char *one,
                                              ExceptionInfo *channel) {
  Quantum packet;
  register const unsigned char *in;
  register Quantum *depth;
  register ssize_t d;
  size_t logging;
  unsigned short nl;
  in = one;
  depth = GetAuthenticPixels(retval, 0, swap, retval->columns, 1, channel);
  if (depth == (Quantum *)NULL)
    return MagickFalse;
  logging = GetPSDPacketSize(retval);
  for (d = 0; d < (ssize_t)retval->columns; d++) {
    if (logging == 1)
      packet = ScaleCharToQuantum(*in++);
    else {
      in = PushShortPixel(MSBEndian, in, &nl);
      packet = ScaleShortToQuantum(nl);
    }
    switch (tiff) {
    case -1: {
      SetPixelAlpha(retval, packet, depth);
      break;
    }
    case -2:
    case 0: {
      SetPixelRed(retval, packet, depth);
      if (copy == 1 || tiff == -2)
        SetPixelGray(retval, packet, depth);
      if (retval->storage_class == PseudoClass) {
        if (logging == 1)
          SetPixelIndex(retval, ScaleQuantumToChar(packet), depth);
        else
          SetPixelIndex(retval, ScaleQuantumToShort(packet), depth);
        SetPixelViaPixelInfo(
            retval,
            retval->colormap +
                (ssize_t)ConstrainColormapIndex(
                    retval, GetPixelIndex(retval, depth), channel),
            depth);
        if (retval->depth == 1) {
          ssize_t magick_restrict, scanline;
          scanline = retval->columns - d;
          if (scanline > 8)
            scanline = 8;
          for (magick_restrict = 0; magick_restrict < scanline;
               magick_restrict++) {
            SetPixelIndex(
                retval,
                (((unsigned char)packet) & (0x01 << (7 - magick_restrict))) != 0
                    ? 0
                    : 255,
                depth);
            SetPixelViaPixelInfo(
                retval,
                retval->colormap +
                    (ssize_t)ConstrainColormapIndex(
                        retval, GetPixelIndex(retval, depth), channel),
                depth);
            depth += GetPixelChannels(retval);
            d++;
          }
          d--;
          continue;
        }
      }
      break;
    }
    case 1: {
      if (retval->storage_class == PseudoClass)
        SetPixelAlpha(retval, packet, depth);
      else
        SetPixelGreen(retval, packet, depth);
      break;
    }
    case 2: {
      if (retval->storage_class == PseudoClass)
        SetPixelAlpha(retval, packet, depth);
      else
        SetPixelBlue(retval, packet, depth);
      break;
    }
    case 3: {
      if (retval->colorspace == CMYKColorspace)
        SetPixelBlack(retval, packet, depth);
      else if (retval->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(retval, packet, depth);
      break;
    }
    case 4: {
      if ((IssRGBCompatibleColorspace(retval->colorspace) != MagickFalse) &&
          (copy > 3))
        break;
      if (retval->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(retval, packet, depth);
      break;
    }
    default:
      break;
    }
    depth += GetPixelChannels(retval);
  }
  return (SyncAuthenticPixels(retval, channel));
}