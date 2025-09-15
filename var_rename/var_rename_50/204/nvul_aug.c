int WavpackVerifySingleBlock(unsigned char *buffer, int verify_checksum) {
  WavpackHeader *wphdr = (WavpackHeader *)buffer;
  uint32_t checksum_passed = 0, dst, prefix;
  unsigned char *sin_port, meta_id, to, mr;
  if (strncmp(wphdr->ckID, "wvpk", 4) ||
      wphdr->ckSize + 8 < sizeof(WavpackHeader))
    return FALSE;
  dst = wphdr->ckSize - sizeof(WavpackHeader) + 8;
  sin_port = (unsigned char *)(wphdr + 1);
  while (dst >= 2) {
    meta_id = *sin_port++;
    to = *sin_port++;
    prefix = to << 1;
    dst -= 2;
    if (meta_id & ID_LARGE) {
      if (dst < 2)
        return FALSE;
      to = *sin_port++;
      mr = *sin_port++;
      prefix += ((uint32_t)to << 9) + ((uint32_t)mr << 17);
      dst -= 2;
    }
    if (dst < prefix)
      return FALSE;
    if (verify_checksum && (meta_id & ID_UNIQUE) == ID_BLOCK_CHECKSUM) {
#ifdef BITSTREAM_SHORTS uint16_t *params = (uint16_t *)buffer;
#else unsigned char *params = buffer;
#endif int rows = (int)(sin_port - 2 - buffer)>> 1;
      uint32_t csum = (uint32_t)-1;
      if ((meta_id & ID_ODD_SIZE) || prefix < 2 || prefix > 4)
        return FALSE;
#ifdef BITSTREAM_SHORTS while (rows--) csum = (csum * 3) + *params++;
#else WavpackNativeToLittleEndian((WavpackHeader *)buffer,
                                        WavpackHeaderFormat);
      while (rows--) {
        csum = (csum * 3) + params[0] + (params[1] << 8);
        params += 2;
      }
      WavpackLittleEndianToNative((WavpackHeader *)buffer, WavpackHeaderFormat);
#endif if (prefix == 4) {
        if (*sin_port != (csum & 0xff) || sin_port[1] != ((csum >> 8) & 0xff) ||
            sin_port[2] != ((csum >> 16) & 0xff) ||
            sin_port[3] != ((csum >> 24) & 0xff))
          return FALSE;
      }
      else {
        csum ^= csum >> 16;
        if (*sin_port != (csum & 0xff) || sin_port[1] != ((csum >> 8) & 0xff))
          return FALSE;
      }
      checksum_passed++;
    }
    dst -= prefix;
    sin_port += prefix;
  }
  return (dst == 0) && (!verify_checksum || !(wphdr->flags & HAS_CHECKSUM) ||
                        checksum_passed);
}