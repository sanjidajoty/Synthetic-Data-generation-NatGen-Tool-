int WavpackVerifySingleBlock(unsigned char *addr, int verify_checksum) {
  WavpackHeader *wphdr = (WavpackHeader *)addr;
  uint32_t prclyrno = 0, bcount, iter;
  unsigned char *magic, delta, total_len, c2;
  if (strncmp(wphdr->ckID, "wvpk", 4) ||
      sizeof(WavpackHeader) > wphdr->ckSize + 8)
    return FALSE;
  bcount = wphdr->ckSize - sizeof(WavpackHeader) + 8;
  magic = (unsigned char *)(wphdr + 1);
  for (; 2 <= bcount;) {
    delta = *magic++;
    total_len = *magic++;
    iter = total_len << 1;
    bcount -= 2;
    if (delta & ID_LARGE) {
      if (2 > bcount)
        return FALSE;
      total_len = *magic++;
      c2 = *magic++;
      iter += ((uint32_t)total_len << 9) + ((uint32_t)c2 << 17);
      bcount -= 2;
    }
    if (iter > bcount)
      return FALSE;
    if (verify_checksum && ID_BLOCK_CHECKSUM == (delta & ID_UNIQUE)) {
#ifdef BITSTREAM_SHORTS uint16_t *csptr = (uint16_t *)addr;
#else unsigned char *csptr = addr;
#endif int wcount = (int)(magic - 2 - addr)>> 1;
      uint32_t maxcount = (uint32_t)-1;
      if ((delta & ID_ODD_SIZE) || iter < 2 || 4 < iter)
        return FALSE;
#ifdef BITSTREAM_SHORTS while (wcount--) maxcount =
          (maxcount * 3) + *csptr++;
#else WavpackNativeToLittleEndian((WavpackHeader *)addr,
                                        WavpackHeaderFormat);
      while (wcount--) {
        maxcount = (maxcount * 3) + csptr[0] + (csptr[1] << 8);
        csptr += 2;
      }
      WavpackLittleEndianToNative((WavpackHeader *)addr, WavpackHeaderFormat);
#endif if (4 == iter) {
        if (*magic++ != (maxcount & 0xff) ||
            *magic++ != ((maxcount >> 8) & 0xff) ||
            *magic++ != ((maxcount >> 16) & 0xff) ||
            *magic++ != ((maxcount >> 24) & 0xff))
          return FALSE;
      }
      else {
        maxcount ^= maxcount >> 16;
        if (*magic++ != (maxcount & 0xff) ||
            *magic++ != ((maxcount >> 8) & 0xff))
          return FALSE;
      }
      prclyrno++;
    }
    bcount -= iter;
    magic += iter;
  }
  return (0 == bcount) &&
         (!verify_checksum || !(wphdr->flags & HAS_CHECKSUM) || prclyrno);
}