static void RemoveICCProfileFromResourceBlock(StringInfo *bim_profile) {
  register const unsigned char *p;
  size_t sgnd;
  unsigned char *settings;
  unsigned int count, long_sans;
  unsigned short user, mid;
  sgnd = GetStringInfoLength(bim_profile);
  if (sgnd < 16)
    return;
  settings = GetStringInfoDatum(bim_profile);
  for (p = settings; (p >= settings) && (p < (settings + sgnd - 16));) {
    register unsigned char *max;
    max = (unsigned char *)p;
    if (LocaleNCompare((const char *)p, "8BIM", 4) != 0)
      break;
    p = PushLongPixel(MSBEndian, p, &long_sans);
    p = PushShortPixel(MSBEndian, p, &user);
    p = PushShortPixel(MSBEndian, p, &mid);
    p = PushLongPixel(MSBEndian, p, &count);
    if (user == 0x0000040f) {
      if ((max + PSDQuantum(count) + 12) < (settings + sgnd - 16)) {
        (void)CopyMagickMemory(max, max + PSDQuantum(count) + 12,
                               sgnd - (PSDQuantum(count) + 12) -
                                   (max - settings));
        SetStringInfoLength(bim_profile, sgnd - (PSDQuantum(count) + 12));
      }
      break;
    }
    p += count;
    if ((count & 0x01) != 0)
      p++;
  }
}