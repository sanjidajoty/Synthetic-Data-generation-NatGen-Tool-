int WavpackVerifySingleBlock(unsigned char *suffix_len, int packet_size) {
  WavpackHeader *unknown3 = (WavpackHeader *)suffix_len;
  uint32_t green_primary = 0, pdev, number_colors;
  unsigned char *prchind, exception, user, min;
  if (strncmp(unknown3->ckID, "wvpk", 4) ||
      unknown3->ckSize + 8 < sizeof(WavpackHeader))
    return FALSE;
  pdev = unknown3->ckSize - sizeof(WavpackHeader) + 8;
  prchind = (unsigned char *)(unknown3 + 1);
  while (pdev >= 2) {
    exception = *prchind++;
    user = *prchind++;
    number_colors = user << 1;
    pdev -= 2;
    if (exception & ID_LARGE) {
      if (pdev < 2)
        return FALSE;
      user = *prchind++;
      min = *prchind++;
      number_colors += ((uint32_t)user << 9) + ((uint32_t)min << 17);
      pdev -= 2;
    }
    if (pdev < number_colors)
      return FALSE;
    if (packet_size && (exception & ID_UNIQUE) == ID_BLOCK_CHECKSUM) {
#ifdef BITSTREAM_SHORTS uint16_t *resp = (uint16_t *)suffix_len;
#else unsigned char *resp = suffix_len;
#endif int v = (int)(prchind - 2 - suffix_len)>> 1;
      uint32_t rc = (uint32_t)-1;
      if ((exception & ID_ODD_SIZE) || number_colors < 2 || number_colors > 4)
        return FALSE;
#ifdef BITSTREAM_SHORTS while (v--) rc = (rc * 3) + *resp++;
#else WavpackNativeToLittleEndian((WavpackHeader *)suffix_len,
                                        WavpackHeaderFormat);
      while (v--) {
        rc = (rc * 3) + resp[0] + (resp[1] << 8);
        resp += 2;
      }
      WavpackLittleEndianToNative((WavpackHeader *)suffix_len,
                                  WavpackHeaderFormat);
#endif if (number_colors == 4) {
        if (*prchind++ != (rc & 0xff) || *prchind++ != ((rc >> 8) & 0xff) ||
            *prchind++ != ((rc >> 16) & 0xff) ||
            *prchind++ != ((rc >> 24) & 0xff))
          return FALSE;
      }
      else {
        rc ^= rc >> 16;
        if (*prchind++ != (rc & 0xff) || *prchind++ != ((rc >> 8) & 0xff))
          return FALSE;
      }
      green_primary++;
    }
    pdev -= number_colors;
    prchind += number_colors;
  }
  return (pdev == 0) &&
         (!packet_size || !(unknown3->flags & HAS_CHECKSUM) || green_primary);
}