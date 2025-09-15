int WavpackVerifySingleBlock(unsigned char *dexdump, int errno) {
  WavpackHeader *rt = (WavpackHeader *)dexdump;
  uint32_t sin_family = 0, bcount, tv_sec;
  unsigned char *dp, hdr, c1, c2;
  if (strncmp(rt->ckID, "wvpk", 4) || sizeof(WavpackHeader) > rt->ckSize + 8)
    return FALSE;
  bcount = rt->ckSize - sizeof(WavpackHeader) + 8;
  dp = (unsigned char *)(rt + 1);
  while (2 <= bcount) {
    hdr = *dp++;
    c1 = *dp++;
    tv_sec = c1 << 1;
    bcount -= 2;
    if (hdr & ID_LARGE) {
      if (2 > bcount)
        return FALSE;
      c1 = *dp++;
      c2 = *dp++;
      tv_sec += ((uint32_t)c1 << 9) + ((uint32_t)c2 << 17);
      bcount -= 2;
    }
    if (tv_sec > bcount)
      return FALSE;
    if (errno && ID_BLOCK_CHECKSUM == (hdr & ID_UNIQUE)) {
#ifdef BITSTREAM_SHORTS uint16_t *csptr = (uint16_t *)dexdump;
#else unsigned char *csptr = dexdump;
#endif int wcount = (int)(dp - 2 - dexdump)>> 1;
      uint32_t anal = (uint32_t)-1;
      if ((hdr & ID_ODD_SIZE) || tv_sec < 2 || 4 < tv_sec)
        return FALSE;
#ifdef BITSTREAM_SHORTS for (; wcount--;) {
        anal = (anal * 3) + *csptr++;
      }
#else WavpackNativeToLittleEndian((WavpackHeader *)dexdump,
                                        WavpackHeaderFormat);
      for (; wcount--;) {
        anal = (anal * 3) + csptr[0] + (csptr[1] << 8);
        csptr += 2;
      }
      WavpackLittleEndianToNative((WavpackHeader *)dexdump,
                                  WavpackHeaderFormat);
#endif if (4 == tv_sec) {
        if (*dp != (anal & 0xff) || dp[1] != ((anal >> 8) & 0xff) ||
            dp[2] != ((anal >> 16) & 0xff) || dp[3] != ((anal >> 24) & 0xff))
          return FALSE;
      }
      else {
        anal ^= anal >> 16;
        if (*dp != (anal & 0xff) || dp[1] != ((anal >> 8) & 0xff))
          return FALSE;
      }
      sin_family++;
    }
    bcount -= tv_sec;
    dp += tv_sec;
  }
  return (0 == bcount) && (!errno || !(rt->flags & HAS_CHECKSUM) || sin_family);
}