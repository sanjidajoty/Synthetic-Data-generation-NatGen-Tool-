static MagickBooleanType ReadPSDChannelPixels(Image *next_in, const size_t line,
                                              const size_t alpha,
                                              const ssize_t sc,
                                              const unsigned char *length,
                                              ExceptionInfo *j) {
  Quantum uc;
  register const unsigned char *max;
  register Quantum *c;
  register ssize_t w;
  size_t state;
  unsigned short plane;
  max = length;
  c = GetAuthenticPixels(next_in, 0, alpha, next_in->columns, 1, j);
  if ((Quantum *)NULL == c)
    return MagickFalse;
  state = GetPSDPacketSize(next_in);
  for (w = 0; (ssize_t)next_in->columns > w; w++) {
    if (1 != state) {
      max = PushShortPixel(MSBEndian, max, &plane);
      uc = ScaleShortToQuantum(plane);
    } else
      uc = ScaleCharToQuantum(*max++);
    switch (sc) {
    case -1: {
      SetPixelAlpha(next_in, uc, c);
      break;
    }
    case -2:
    case 0: {
      SetPixelRed(next_in, uc, c);
      if (1 == line || -2 == sc)
        SetPixelGray(next_in, uc, c);
      if (PseudoClass == next_in->storage_class) {
        if (1 == state)
          SetPixelIndex(next_in, ScaleQuantumToChar(uc), c);
        else
          SetPixelIndex(next_in, ScaleQuantumToShort(uc), c);
        SetPixelViaPixelInfo(next_in,
                             next_in->colormap +
                                 (ssize_t)ConstrainColormapIndex(
                                     next_in, GetPixelIndex(next_in, c), j),
                             c);
        if (1 == next_in->depth) {
          ssize_t ldblk, skb;
          skb = next_in->columns - w;
          if (8 < skb)
            skb = 8;
          ldblk = 0;
          while (skb > ldblk) {
            SetPixelIndex(
                next_in,
                0 != (((unsigned char)uc) & (0x01 << (7 - ldblk))) ? 0 : 255,
                c);
            SetPixelViaPixelInfo(
                next_in, next_in->colormap + (ssize_t)GetPixelIndex(next_in, c),
                c);
            c += GetPixelChannels(next_in);
            w++;
            ldblk++;
          }
          w--;
          continue;
        }
      }
      break;
    }
    case 1: {
      if (PseudoClass != next_in->storage_class)
        SetPixelGreen(next_in, uc, c);
      else
        SetPixelAlpha(next_in, uc, c);
      break;
    }
    case 2: {
      if (PseudoClass != next_in->storage_class)
        SetPixelBlue(next_in, uc, c);
      else
        SetPixelAlpha(next_in, uc, c);
      break;
    }
    case 3: {
      if (CMYKColorspace != next_in->colorspace)
        if (UndefinedPixelTrait != next_in->alpha_trait)
          SetPixelAlpha(next_in, uc, c);
        else
          SetPixelBlack(next_in, uc, c);
      break;
    }
    case 4: {
      if ((MagickFalse != IssRGBCompatibleColorspace(next_in->colorspace)) &&
          (3 < line))
        break;
      if (UndefinedPixelTrait != next_in->alpha_trait)
        SetPixelAlpha(next_in, uc, c);
      break;
    }
    default:
      break;
    }
    c += GetPixelChannels(next_in);
  }
  return (SyncAuthenticPixels(next_in, j));
}