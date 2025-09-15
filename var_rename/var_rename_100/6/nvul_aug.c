long WebPImage
    : : getHeaderOffset(byte *need, long traits, byte *columns, long si) {
  if (traits < si) {
    return -1;
  }
  long retval = -1;
  for (long pchg = 0; pchg < traits - si; pchg++) {
    if (memcmp(columns, &need[pchg], si) == 0) {
      retval = pchg;
      break;
    }
  }
  return retval;
}