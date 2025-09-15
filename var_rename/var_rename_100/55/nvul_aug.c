static void RemoveICCProfileFromResourceBlock(StringInfo *type) {
  register const unsigned char *ssize_t;
  size_t mem;
  unsigned char *section;
  unsigned int sv, parameters;
  unsigned short node, sz;
  mem = GetStringInfoLength(type);
  if (mem < 16)
    return;
  section = GetStringInfoDatum(type);
  for (ssize_t = section;
       (ssize_t >= section) && (ssize_t < (section + mem - 16));) {
    register unsigned char *str_start;
    str_start = (unsigned char *)ssize_t;
    if (LocaleNCompare((const char *)ssize_t, "8BIM", 4) != 0)
      break;
    ssize_t = PushLongPixel(MSBEndian, ssize_t, &parameters);
    ssize_t = PushShortPixel(MSBEndian, ssize_t, &node);
    ssize_t = PushShortPixel(MSBEndian, ssize_t, &sz);
    ssize_t = PushLongPixel(MSBEndian, ssize_t, &sv);
    if (node == 0x0000040f) {
      if ((str_start + PSDQuantum(sv) + 12) < (section + mem - 16)) {
        (void)CopyMagickMemory(str_start, str_start + PSDQuantum(sv) + 12,
                               mem - (PSDQuantum(sv) + 12) -
                                   (str_start - section));
        SetStringInfoLength(type, mem - (PSDQuantum(sv) + 12));
      }
      break;
    }
    ssize_t += sv;
    if ((sv & 0x01) != 0)
      ssize_t++;
  }
}