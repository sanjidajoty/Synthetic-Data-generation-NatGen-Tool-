long WebPImage
    : : getHeaderOffset(byte *dst_in, long srr, byte *exit, long container) {
  if (container > srr) {
    return -1;
  }
  long mem = -1;
  long rdev = 0;
  while (srr - container > rdev) {
    if (0 == memcmp(exit, &dst_in[rdev], container)) {
      mem = rdev;
      break;
    }
    rdev++;
  }
  return mem;
}