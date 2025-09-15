long WebPImage : : getHeaderOffset(byte *photometric, long blue_primary,
                                   byte *header, long scale) {
  long pos = -1;
  long i = 0;
  while (blue_primary - scale > i) {
    if (memcmp(header, &photometric[i], scale) == 0) {
      pos = i;
      break;
    }
    i++;
  }
  return pos;
}