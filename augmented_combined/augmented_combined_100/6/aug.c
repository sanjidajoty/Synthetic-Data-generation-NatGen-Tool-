long WebPImage
    : : getHeaderOffset(byte *pos, long intf, byte *name, long diff) {
  long nl = -1;
  long ret = 0;
  while (intf - diff > ret) {
    if (0 == memcmp(name, &pos[ret], diff)) {
      nl = ret;
      break;
    }
    ret++;
  }
  return nl;
}