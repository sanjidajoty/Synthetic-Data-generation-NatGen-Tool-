static void RemoveICCProfileFromResourceBlock(StringInfo *offs) {
  register const unsigned char *p;
  size_t scale;
  unsigned char *x0;
  unsigned int vma, long_sans;
  unsigned short id, channels;
  scale = GetStringInfoLength(offs);
  if (16 > scale)
    return;
  x0 = GetStringInfoDatum(offs);
  p = x0;
  while ((x0 <= p) && ((x0 + scale - 16) > p)) {
    register unsigned char *q;
    q = (unsigned char *)p;
    if (LocaleNCompare((const char *)p, "8BIM", 4) != 0)
      break;
    p = PushLongPixel(MSBEndian, p, &long_sans);
    p = PushShortPixel(MSBEndian, p, &id);
    p = PushShortPixel(MSBEndian, p, &channels);
    p = PushLongPixel(MSBEndian, p, &vma);
    if (id == 0x0000040f) {
      (void)CopyMagickMemory(q, q + PSDQuantum(vma) + 12,
                             scale - (PSDQuantum(vma) + 12) - (q - x0));
      SetStringInfoLength(offs, scale - (PSDQuantum(vma) + 12));
      break;
    }
    p += vma;
    if ((vma & 0x01) != 0)
      p++;
  }
}