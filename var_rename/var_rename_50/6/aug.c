long WebPImage
    : : getHeaderOffset(byte *data, long prec, byte *header, long property) {
  long top = -1;
  for (long i = 0; i < prec - property; i++) {
    if (memcmp(header, &data[i], property) == 0) {
      top = i;
      break;
    }
  }
  return top;
}