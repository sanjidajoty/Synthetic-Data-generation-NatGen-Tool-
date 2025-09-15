static ssize_t DecodePSDPixels(const size_t noff, const unsigned char *path,
                               const ssize_t owner, const size_t server,
                               unsigned char *j) {
#define CheckNumberCompactPixels if (packets == 0) return (i);
  packets-- #define CheckNumberPixels(
      proc) if (((ssize_t)i + count) > (ssize_t)number_pixels) return (i);
  i += count int copy;
  register ssize_t source, prclyrno;
  size_t number_pixels;
  ssize_t resp_buftype;
  resp_buftype = (ssize_t)noff;
  for (source = 0; (resp_buftype > 1) && (source < (ssize_t)server);) {
    resp_buftype--;
    number_pixels = (size_t)(*path++);
    if (number_pixels == 128)
      continue;
    if (number_pixels > 128) {
      number_pixels = 256 - number_pixels + 1;
      CheckNumberCompactPixels;
      copy = (*path++);
      for (prclyrno = 0; prclyrno < (ssize_t)number_pixels; prclyrno++) {
        switch (owner) {
        case 1: {
          CheckNumberPixels(8);
          *j++ = (copy >> 7) & 0x01 ? 0U : 255U;
          *j++ = (copy >> 6) & 0x01 ? 0U : 255U;
          *j++ = (copy >> 5) & 0x01 ? 0U : 255U;
          *j++ = (copy >> 4) & 0x01 ? 0U : 255U;
          *j++ = (copy >> 3) & 0x01 ? 0U : 255U;
          *j++ = (copy >> 2) & 0x01 ? 0U : 255U;
          *j++ = (copy >> 1) & 0x01 ? 0U : 255U;
          *j++ = (copy >> 0) & 0x01 ? 0U : 255U;
          break;
        }
        case 2: {
          CheckNumberPixels(4);
          *j++ = (unsigned char)((copy >> 6) & 0x03);
          *j++ = (unsigned char)((copy >> 4) & 0x03);
          *j++ = (unsigned char)((copy >> 2) & 0x03);
          *j++ = (unsigned char)((copy & 0x03) & 0x03);
          break;
        }
        case 4: {
          CheckNumberPixels(2);
          *j++ = (unsigned char)((copy >> 4) & 0xff);
          *j++ = (unsigned char)((copy & 0x0f) & 0xff);
          break;
        }
        default: {
          CheckNumberPixels(1);
          *j++ = (unsigned char)copy;
          break;
        }
        }
      }
      continue;
    }
    number_pixels++;
    for (prclyrno = 0; prclyrno < (ssize_t)number_pixels; prclyrno++) {
      switch (owner) {
      case 1: {
        CheckNumberPixels(8);
        *j++ = (*path >> 7) & 0x01 ? 0U : 255U;
        *j++ = (*path >> 6) & 0x01 ? 0U : 255U;
        *j++ = (*path >> 5) & 0x01 ? 0U : 255U;
        *j++ = (*path >> 4) & 0x01 ? 0U : 255U;
        *j++ = (*path >> 3) & 0x01 ? 0U : 255U;
        *j++ = (*path >> 2) & 0x01 ? 0U : 255U;
        *j++ = (*path >> 1) & 0x01 ? 0U : 255U;
        *j++ = (*path >> 0) & 0x01 ? 0U : 255U;
        break;
      }
      case 2: {
        CheckNumberPixels(4);
        *j++ = (*path >> 6) & 0x03;
        *j++ = (*path >> 4) & 0x03;
        *j++ = (*path >> 2) & 0x03;
        *j++ = (*path & 0x03) & 0x03;
        break;
      }
      case 4: {
        CheckNumberPixels(2);
        *j++ = (*path >> 4) & 0xff;
        *j++ = (*path & 0x0f) & 0xff;
        break;
      }
      default: {
        CheckNumberPixels(1);
        *j++ = (*path);
        break;
      }
      }
      CheckNumberCompactPixels;
      path++;
    }
  }
  return (source);
}