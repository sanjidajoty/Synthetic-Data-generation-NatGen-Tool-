static void RemoveICCProfileFromResourceBlock(StringInfo *size) {
  register const unsigned char *ymax;
  size_t version;
  unsigned char *buff;
  unsigned int rsp, result;
  unsigned short cp, ldblk;
  version = GetStringInfoLength(size);
  if (16 > version)
    return;
  buff = GetStringInfoDatum(size);
  ymax = buff;
  while ((buff <= ymax) && ((buff + version - 16) > ymax)) {
    register unsigned char *vda_name;
    vda_name = (unsigned char *)ymax;
    if (0 != LocaleNCompare((const char *)ymax, "8BIM", 4))
      break;
    ymax = PushLongPixel(MSBEndian, ymax, &result);
    ymax = PushShortPixel(MSBEndian, ymax, &cp);
    ymax = PushShortPixel(MSBEndian, ymax, &ldblk);
    ymax = PushLongPixel(MSBEndian, ymax, &rsp);
    if (0x0000040f == cp) {
      (void)CopyMagickMemory(vda_name, vda_name + PSDQuantum(rsp) + 12,
                             version - (PSDQuantum(rsp) + 12) -
                                 (vda_name - buff));
      SetStringInfoLength(size, version - (PSDQuantum(rsp) + 12));
      break;
    }
    ymax += rsp;
    if (0 != (rsp & 0x01))
      ymax++;
  }
}