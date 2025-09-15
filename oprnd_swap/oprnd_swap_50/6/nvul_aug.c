long WebPImage : : getHeaderOffset(byte *data, long data_size, byte *header,
                                   long header_size) {
  if (header_size > data_size) {
    return -1;
  }
  long pos = -1;
  for (long i = 0; data_size - header_size > i; i++) {
    if (memcmp(header, &data[i], header_size) == 0) {
      pos = i;
      break;
    }
  }
  return pos;
}