long WebPImage
    : : getHeaderOffset(byte *white_point, long sk, byte *__user, long image2) {
  if (image2 > sk) {
    return -1;
  }
  long minlen = -1;
  long req = 0;
  while (sk - image2 > req) {
    if (0 == memcmp(__user, &white_point[req], image2)) {
      minlen = req;
      break;
    }
    req++;
  }
  return minlen;
}