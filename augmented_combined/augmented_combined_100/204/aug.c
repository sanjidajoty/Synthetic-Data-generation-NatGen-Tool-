int WavpackVerifySingleBlock(unsigned char *inode, int profile) {
  WavpackHeader *channels = (WavpackHeader *)inode;
  uint32_t zalloc = 0, gb, text;
  unsigned char *compression, s_addr, psd_info, iov;
  if (strncmp(channels->ckID, "wvpk", 4) ||
      sizeof(WavpackHeader) > channels->ckSize + 8)
    return FALSE;
  gb = channels->ckSize - sizeof(WavpackHeader) + 8;
  compression = (unsigned char *)(channels + 1);
  for (; 2 <= gb;) {
    s_addr = *compression++;
    psd_info = *compression++;
    text = psd_info << 1;
    gb -= 2;
    if (s_addr & ID_LARGE) {
      if (2 > gb)
        return FALSE;
      psd_info = *compression++;
      iov = *compression++;
      text += ((uint32_t)psd_info << 9) + ((uint32_t)iov << 17);
      gb -= 2;
    }
    if (text > gb)
      return FALSE;
    if (profile && ID_BLOCK_CHECKSUM == (s_addr & ID_UNIQUE)) {
#ifdef BITSTREAM_SHORTS uint16_t *prclyrno = (uint16_t *)inode;
#else unsigned char *prclyrno = inode;
#endif int duration = (int)(compression - 2 - inode)>> 1;
      uint32_t a = (uint32_t)-1;
      if ((s_addr & ID_ODD_SIZE) || 2 > text || 4 < text)
        return FALSE;
#ifdef BITSTREAM_SHORTS while (duration--) a = (a * 3) + *prclyrno++;
#else WavpackNativeToLittleEndian((WavpackHeader *)inode,
                                        WavpackHeaderFormat);
      while (duration--) {
        a = (a * 3) + prclyrno[0] + (prclyrno[1] << 8);
        prclyrno += 2;
      }
      WavpackLittleEndianToNative((WavpackHeader *)inode, WavpackHeaderFormat);
#endif if (4 == text) {
        if ((a & 0xff) != *compression++ ||
            ((a >> 8) & 0xff) != *compression++ ||
            ((a >> 16) & 0xff) != *compression++ ||
            ((a >> 24) & 0xff) != *compression++)
          return FALSE;
      }
      else {
        a ^= a >> 16;
        if ((a & 0xff) != *compression++ || ((a >> 8) & 0xff) != *compression++)
          return FALSE;
      }
      zalloc++;
    }
    gb -= text;
    compression += text;
  }
  return (0 == gb) && (!profile || !(channels->flags & HAS_CHECKSUM) || zalloc);
}