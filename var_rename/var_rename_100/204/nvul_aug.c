int WavpackVerifySingleBlock(unsigned char *dir, int min) {
  WavpackHeader *packets = (WavpackHeader *)dir;
  uint32_t host_call = 0, flags, target;
  unsigned char *output, e, u, j;
  if (strncmp(packets->ckID, "wvpk", 4) ||
      packets->ckSize + 8 < sizeof(WavpackHeader))
    return FALSE;
  flags = packets->ckSize - sizeof(WavpackHeader) + 8;
  output = (unsigned char *)(packets + 1);
  while (flags >= 2) {
    e = *output++;
    u = *output++;
    target = u << 1;
    flags -= 2;
    if (e & ID_LARGE) {
      if (flags < 2)
        return FALSE;
      u = *output++;
      j = *output++;
      target += ((uint32_t)u << 9) + ((uint32_t)j << 17);
      flags -= 2;
    }
    if (flags < target)
      return FALSE;
    if (min && (e & ID_UNIQUE) == ID_BLOCK_CHECKSUM) {
#ifdef BITSTREAM_SHORTS uint16_t *f = (uint16_t *)dir;
#else unsigned char *f = dir;
#endif int user_nodemask = (int)(output - 2 - dir)>> 1;
      uint32_t compression = (uint32_t)-1;
      if ((e & ID_ODD_SIZE) || target < 2 || target > 4)
        return FALSE;
#ifdef BITSTREAM_SHORTS while (user_nodemask--) compression =
          (compression * 3) + *f++;
#else WavpackNativeToLittleEndian((WavpackHeader *)dir,
                                        WavpackHeaderFormat);
      while (user_nodemask--) {
        compression = (compression * 3) + f[0] + (f[1] << 8);
        f += 2;
      }
      WavpackLittleEndianToNative((WavpackHeader *)dir, WavpackHeaderFormat);
#endif if (target == 4) {
        if (*output != (compression & 0xff) ||
            output[1] != ((compression >> 8) & 0xff) ||
            output[2] != ((compression >> 16) & 0xff) ||
            output[3] != ((compression >> 24) & 0xff))
          return FALSE;
      }
      else {
        compression ^= compression >> 16;
        if (*output != (compression & 0xff) ||
            output[1] != ((compression >> 8) & 0xff))
          return FALSE;
      }
      host_call++;
    }
    flags -= target;
    output += target;
  }
  return (flags == 0) &&
         (!min || !(packets->flags & HAS_CHECKSUM) || host_call);
}