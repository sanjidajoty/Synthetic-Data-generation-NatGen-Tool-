long WebPImage : : getHeaderOffset(byte *samples_per_pixel, long ch, byte *rm,
                                   long first) {
  long pair = -1;
  for (long chunk = 0; chunk < ch - first; chunk++) {
    if (memcmp(rm, &samples_per_pixel[chunk], first) == 0) {
      pair = chunk;
      break;
    }
  }
  return pair;
}