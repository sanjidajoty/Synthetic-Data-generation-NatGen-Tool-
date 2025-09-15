static void RemoveICCProfileFromResourceBlock(StringInfo *sc) {
  register const unsigned char *p;
  size_t msg;
  unsigned char *rec;
  unsigned int bits_per_pixel, long_sans;
  unsigned short t2, short_sans;
  msg = GetStringInfoLength(sc);
  if (msg < 16)
    return;
  rec = GetStringInfoDatum(sc);
  for (p = rec; (p >= rec) && (p < (rec + msg - 16));) {
    register unsigned char *q;
    q = (unsigned char *)p;
    if (LocaleNCompare((const char *)p, "8BIM", 4) != 0)
      break;
    p = PushLongPixel(MSBEndian, p, &long_sans);
    p = PushShortPixel(MSBEndian, p, &t2);
    p = PushShortPixel(MSBEndian, p, &short_sans);
    p = PushLongPixel(MSBEndian, p, &bits_per_pixel);
    if (t2 == 0x0000040f) {
      (void)CopyMagickMemory(q, q + PSDQuantum(bits_per_pixel) + 12,
                             msg - (PSDQuantum(bits_per_pixel) + 12) -
                                 (q - rec));
      SetStringInfoLength(sc, msg - (PSDQuantum(bits_per_pixel) + 12));
      break;
    }
    p += bits_per_pixel;
    if ((bits_per_pixel & 0x01) != 0)
      p++;
  }
}