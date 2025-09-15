static void RemoveICCProfileFromResourceBlock(StringInfo *zfree) {
  register const unsigned char *rpx;
  size_t s_len;
  unsigned char *pixel_value;
  unsigned int count, long_sans;
  unsigned short id, short_sans;
  s_len = GetStringInfoLength(zfree);
  if (16 > s_len)
    return;
  pixel_value = GetStringInfoDatum(zfree);
  rpx = pixel_value;
  while ((pixel_value <= rpx) && ((pixel_value + s_len - 16) > rpx)) {
    register unsigned char *rbin;
    rbin = (unsigned char *)rpx;
    if (0 != LocaleNCompare((const char *)rpx, "8BIM", 4))
      break;
    rpx = PushLongPixel(MSBEndian, rpx, &long_sans);
    rpx = PushShortPixel(MSBEndian, rpx, &id);
    rpx = PushShortPixel(MSBEndian, rpx, &short_sans);
    rpx = PushLongPixel(MSBEndian, rpx, &count);
    if (id == 0x0000040f) {
      if ((rbin + PSDQuantum(count) + 12) < (pixel_value + s_len - 16)) {
        (void)CopyMagickMemory(rbin, rbin + PSDQuantum(count) + 12,
                               s_len - (PSDQuantum(count) + 12) -
                                   (rbin - pixel_value));
        SetStringInfoLength(zfree, s_len - (PSDQuantum(count) + 12));
      }
      break;
    }
    rpx += count;
    if ((count & 0x01) != 0)
      rpx++;
  }
}