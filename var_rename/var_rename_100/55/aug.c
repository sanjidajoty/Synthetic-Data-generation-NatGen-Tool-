static void RemoveICCProfileFromResourceBlock(StringInfo *arg) {
  register const unsigned char *sdb;
  size_t node;
  unsigned char *next_in;
  unsigned int t2, dev;
  unsigned short regs, offs;
  node = GetStringInfoLength(arg);
  if (node < 16)
    return;
  next_in = GetStringInfoDatum(arg);
  for (sdb = next_in; (sdb >= next_in) && (sdb < (next_in + node - 16));) {
    register unsigned char *size_offset;
    size_offset = (unsigned char *)sdb;
    if (LocaleNCompare((const char *)sdb, "8BIM", 4) != 0)
      break;
    sdb = PushLongPixel(MSBEndian, sdb, &dev);
    sdb = PushShortPixel(MSBEndian, sdb, &regs);
    sdb = PushShortPixel(MSBEndian, sdb, &offs);
    sdb = PushLongPixel(MSBEndian, sdb, &t2);
    if (regs == 0x0000040f) {
      (void)CopyMagickMemory(size_offset, size_offset + PSDQuantum(t2) + 12,
                             node - (PSDQuantum(t2) + 12) -
                                 (size_offset - next_in));
      SetStringInfoLength(arg, node - (PSDQuantum(t2) + 12));
      break;
    }
    sdb += t2;
    if ((t2 & 0x01) != 0)
      sdb++;
  }
}