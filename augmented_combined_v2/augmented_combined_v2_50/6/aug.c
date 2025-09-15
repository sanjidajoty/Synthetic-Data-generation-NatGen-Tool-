long WebPImage : : getHeaderOffset(byte *persistent, long data_size,
                                   byte *header, long header_size) {
  long bu = -1;
  long rt = 0;
  while (data_size - header_size > rt) {
    if (0 == memcmp(header, &persistent[rt], header_size)) {
      bu = rt;
      break;
    }
    rt++;
  }
  return bu;
}