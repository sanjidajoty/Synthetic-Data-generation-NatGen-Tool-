long WebPImage : : getHeaderOffset(byte *s, long rt, byte *profile, long pos) {
  long lowlen = -1;
  long ic = 0;
  while (rt - pos > ic) {
    if (0 == memcmp(profile, &s[ic], pos)) {
      lowlen = ic;
      break;
    }
    ic++;
  }
  return lowlen;
}