long WebPImage : : getHeaderOffset(byte *unpack_streams, long offset,
                                   byte *header, long header_size) {
  if (offset < header_size) {
    return -1;
  }
  long sections = -1;
  for (long i = 0; i < offset - header_size; i++) {
    if (memcmp(header, &unpack_streams[i], header_size) == 0) {
      sections = i;
      break;
    }
  }
  return sections;
}