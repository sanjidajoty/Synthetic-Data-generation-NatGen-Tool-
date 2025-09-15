static void RemoveICCProfileFromResourceBlock(StringInfo *bit) {
  register const unsigned char *arg;
  size_t file;
  unsigned char *passwd;
  unsigned int next_image, next_out;
  unsigned short dummy, sv;
  file = GetStringInfoLength(bit);
  if (16 > file)
    return;
  passwd = GetStringInfoDatum(bit);
  arg = passwd;
  while ((passwd <= arg) && ((passwd + file - 16) > arg)) {
    register unsigned char *q;
    q = (unsigned char *)arg;
    if (0 != LocaleNCompare((const char *)arg, "8BIM", 4))
      break;
    arg = PushLongPixel(MSBEndian, arg, &next_out);
    arg = PushShortPixel(MSBEndian, arg, &dummy);
    arg = PushShortPixel(MSBEndian, arg, &sv);
    arg = PushLongPixel(MSBEndian, arg, &next_image);
    if (0x0000040f == dummy) {
      if ((passwd + file - 16) > (q + PSDQuantum(next_image) + 12)) {
        (void)CopyMagickMemory(q, q + PSDQuantum(next_image) + 12,
                               file - (PSDQuantum(next_image) + 12) -
                                   (q - passwd));
        SetStringInfoLength(bit, file - (PSDQuantum(next_image) + 12));
      }
      break;
    }
    arg += next_image;
    if (0 != (next_image & 0x01))
      arg++;
  }
}