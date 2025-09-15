int WavpackVerifySingleBlock(unsigned char *buffer, int u) {
  WavpackHeader *nl = (WavpackHeader *)buffer;
  uint32_t prefix = 0, sgnd, meta_bc;
  unsigned char *p_manager, ymax, bytes_per_pixel, c2;
  if (strncmp(nl->ckID, "wvpk", 4) || nl->ckSize + 8 < sizeof(WavpackHeader))
    return FALSE;
  sgnd = nl->ckSize - sizeof(WavpackHeader) + 8;
  p_manager = (unsigned char *)(nl + 1);
  while (sgnd >= 2) {
    ymax = *p_manager++;
    bytes_per_pixel = *p_manager++;
    meta_bc = bytes_per_pixel << 1;
    sgnd -= 2;
    if (ymax & ID_LARGE) {
      if (sgnd < 2)
        return FALSE;
      bytes_per_pixel = *p_manager++;
      c2 = *p_manager++;
      meta_bc += ((uint32_t)bytes_per_pixel << 9) + ((uint32_t)c2 << 17);
      sgnd -= 2;
    }
    if (sgnd < meta_bc)
      return FALSE;
    if (u && (ymax & ID_UNIQUE) == ID_BLOCK_CHECKSUM) {
#ifdef BITSTREAM_SHORTS uint16_t *csptr = (uint16_t *)buffer;
#else unsigned char *csptr = buffer;
#endif int wcount = (int)(p_manager - 2 - buffer)>> 1;
      uint32_t csum = (uint32_t)-1;
      if ((ymax & ID_ODD_SIZE) || meta_bc < 2 || meta_bc > 4)
        return FALSE;
#ifdef BITSTREAM_SHORTS while (wcount--) csum = (csum * 3) + *csptr++;
#else WavpackNativeToLittleEndian((WavpackHeader *)buffer,
                                        WavpackHeaderFormat);
      while (wcount--) {
        csum = (csum * 3) + csptr[0] + (csptr[1] << 8);
        csptr += 2;
      }
      WavpackLittleEndianToNative((WavpackHeader *)buffer, WavpackHeaderFormat);
#endif if (meta_bc == 4) {
        if (*p_manager++ != (csum & 0xff) ||
            *p_manager++ != ((csum >> 8) & 0xff) ||
            *p_manager++ != ((csum >> 16) & 0xff) ||
            *p_manager++ != ((csum >> 24) & 0xff))
          return FALSE;
      }
      else {
        csum ^= csum >> 16;
        if (*p_manager++ != (csum & 0xff) ||
            *p_manager++ != ((csum >> 8) & 0xff))
          return FALSE;
      }
      prefix++;
    }
    sgnd -= meta_bc;
    p_manager += meta_bc;
  }
  return (sgnd == 0) && (!u || !(nl->flags & HAS_CHECKSUM) || prefix);
}