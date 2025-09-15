int WavpackVerifySingleBlock(unsigned char *buffer, int verify_checksum) {
  WavpackHeader *wphdr = (WavpackHeader *)buffer;
  uint32_t checksum_passed = 0, bcount, meta_bc;
  unsigned char *dp, meta_id, c1, c2;
  if (strncmp(wphdr->ckID, "wvpk", 4) ||
      sizeof(WavpackHeader) > wphdr->ckSize + 8)
    return FALSE;
  bcount = wphdr->ckSize - sizeof(WavpackHeader) + 8;
  dp = (unsigned char *)(wphdr + 1);
  while (2 <= bcount) {
    meta_id = *dp++;
    c1 = *dp++;
    meta_bc = c1 << 1;
    bcount -= 2;
    if (meta_id & ID_LARGE) {
      if (2 > bcount)
        return FALSE;
      c1 = *dp++;
      c2 = *dp++;
      meta_bc += ((uint32_t)c1 << 9) + ((uint32_t)c2 << 17);
      bcount -= 2;
    }
    if (meta_bc > bcount)
      return FALSE;
    if (verify_checksum && ID_BLOCK_CHECKSUM == (meta_id & ID_UNIQUE)) {
#ifdef BITSTREAM_SHORTS uint16_t *csptr = (uint16_t *)buffer;
#else unsigned char *csptr = buffer;
#endif int wcount = (int)(dp - 2 - buffer)>> 1;
      uint32_t csum = (uint32_t)-1;
      if ((meta_id & ID_ODD_SIZE) || 2 > meta_bc || 4 < meta_bc)
        return FALSE;
#ifdef BITSTREAM_SHORTS while (wcount--) csum = (csum * 3) + *csptr++;
#else WavpackNativeToLittleEndian((WavpackHeader *)buffer,
                                        WavpackHeaderFormat);
      while (wcount--) {
        csum = (csum * 3) + csptr[0] + (csptr[1] << 8);
        csptr += 2;
      }
      WavpackLittleEndianToNative((WavpackHeader *)buffer, WavpackHeaderFormat);
#endif if (4 == meta_bc) {
        if ((csum & 0xff) != *dp++ || ((csum >> 8) & 0xff) != *dp++ ||
            ((csum >> 16) & 0xff) != *dp++ || ((csum >> 24) & 0xff) != *dp++)
          return FALSE;
      }
      else {
        csum ^= csum >> 16;
        if ((csum & 0xff) != *dp++ || ((csum >> 8) & 0xff) != *dp++)
          return FALSE;
      }
      checksum_passed++;
    }
    bcount -= meta_bc;
    dp += meta_bc;
  }
  return (0 == bcount) && (!verify_checksum || !(wphdr->flags & HAS_CHECKSUM) ||
                           checksum_passed);
}