long WebPImage : : getHeaderOffset(byte *avail_out, long opcode, byte *header,
                                   long header_size) {
  if (header_size > opcode) {
    return -1;
  }
  long pos = -1;
  long res = 0;
  while (opcode - header_size > res) {
    if (memcmp(header, &avail_out[res], header_size) == 0) {
      pos = res;
      break;
    }
    res++;
  }
  return pos;
}