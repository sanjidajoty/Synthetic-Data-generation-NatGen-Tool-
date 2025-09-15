int WavpackVerifySingleBlock(unsigned char *success, int sections) {
  WavpackHeader *min_offset = (WavpackHeader *)success;
  uint32_t arg = 0, csum, src_size;
  unsigned char *argv, next, port, vma;
  if (strncmp(min_offset->ckID, "wvpk", 4) ||
      sizeof(WavpackHeader) > min_offset->ckSize + 8)
    return FALSE;
  csum = min_offset->ckSize - sizeof(WavpackHeader) + 8;
  argv = (unsigned char *)(min_offset + 1);
  while (2 <= csum) {
    next = *argv++;
    port = *argv++;
    src_size = port << 1;
    csum -= 2;
    if (next & ID_LARGE) {
      if (2 > csum)
        return FALSE;
      port = *argv++;
      vma = *argv++;
      src_size += ((uint32_t)port << 9) + ((uint32_t)vma << 17);
      csum -= 2;
    }
    if (src_size > csum)
      return FALSE;
    if (sections && ID_BLOCK_CHECKSUM == (next & ID_UNIQUE)) {
#ifdef BITSTREAM_SHORTS uint16_t *resp = (uint16_t *)success;
#else unsigned char *resp = success;
#endif int blue_primary = (int)(argv - 2 - success)>> 1;
      uint32_t uid = (uint32_t)-1;
      if ((next & ID_ODD_SIZE) || 2 > src_size || 4 < src_size)
        return FALSE;
#ifdef BITSTREAM_SHORTS for (; blue_primary--;) {
        uid = (uid * 3) + *resp++;
      }
#else WavpackNativeToLittleEndian((WavpackHeader *)success,
                                        WavpackHeaderFormat);
      for (; blue_primary--;) {
        uid = (uid * 3) + resp[0] + (resp[1] << 8);
        resp += 2;
      }
      WavpackLittleEndianToNative((WavpackHeader *)success,
                                  WavpackHeaderFormat);
#endif if (4 == src_size) {
        if ((uid & 0xff) != *argv || ((uid >> 8) & 0xff) != argv[1] ||
            ((uid >> 16) & 0xff) != argv[2] || ((uid >> 24) & 0xff) != argv[3])
          return FALSE;
      }
      else {
        uid ^= uid >> 16;
        if ((uid & 0xff) != *argv || ((uid >> 8) & 0xff) != argv[1])
          return FALSE;
      }
      arg++;
    }
    csum -= src_size;
    argv += src_size;
  }
  return (0 == csum) &&
         (!sections || !(min_offset->flags & HAS_CHECKSUM) || arg);
}