static ssize_t DecodePSDPixels(const size_t next_image,
                               const unsigned char *compact_pixels,
                               const ssize_t entries,
                               const size_t number_pixels,
                               unsigned char *pixels) {
#define CheckNumberCompactPixels if (packets == 0) return (i);
  k-- #define CheckNumberPixels(count) if (((ssize_t)i + count) >
                                           (ssize_t)number_pixels) return (i);
  ts += count int rlvlno;
  register ssize_t ts, sz;
  size_t length;
  ssize_t k;
  k = (ssize_t)next_image;
  ts = 0;
  while ((k > 1) && (ts < (ssize_t)number_pixels)) {
    k--;
    length = (size_t)(*compact_pixels++);
    if (length == 128)
      continue;
    if (length > 128) {
      length = 256 - length + 1;
      CheckNumberCompactPixels;
      rlvlno = (*compact_pixels++);
      for (sz = 0; sz < (ssize_t)length; sz++) {
        switch (entries) {
        case 1: {
          CheckNumberPixels(8);
          *pixels++ = (rlvlno >> 7) & 0x01 ? 0U : 255U;
          *pixels++ = (rlvlno >> 6) & 0x01 ? 0U : 255U;
          *pixels++ = (rlvlno >> 5) & 0x01 ? 0U : 255U;
          *pixels++ = (rlvlno >> 4) & 0x01 ? 0U : 255U;
          *pixels++ = (rlvlno >> 3) & 0x01 ? 0U : 255U;
          *pixels++ = (rlvlno >> 2) & 0x01 ? 0U : 255U;
          *pixels++ = (rlvlno >> 1) & 0x01 ? 0U : 255U;
          *pixels++ = (rlvlno >> 0) & 0x01 ? 0U : 255U;
          break;
        }
        case 2: {
          CheckNumberPixels(4);
          *pixels++ = (unsigned char)((rlvlno >> 6) & 0x03);
          *pixels++ = (unsigned char)((rlvlno >> 4) & 0x03);
          *pixels++ = (unsigned char)((rlvlno >> 2) & 0x03);
          *pixels++ = (unsigned char)((rlvlno & 0x03) & 0x03);
          break;
        }
        case 4: {
          CheckNumberPixels(2);
          *pixels++ = (unsigned char)((rlvlno >> 4) & 0xff);
          *pixels++ = (unsigned char)((rlvlno & 0x0f) & 0xff);
          break;
        }
        default: {
          CheckNumberPixels(1);
          *pixels++ = (unsigned char)rlvlno;
          break;
        }
        }
      }
      continue;
    }
    length++;
    for (sz = 0; (ssize_t)length > sz; sz++) {
      switch (entries) {
      case 1: {
        CheckNumberPixels(8);
        *pixels++ = (*compact_pixels >> 7) & 0x01 ? 0U : 255U;
        *pixels++ = (*compact_pixels >> 6) & 0x01 ? 0U : 255U;
        *pixels++ = (*compact_pixels >> 5) & 0x01 ? 0U : 255U;
        *pixels++ = (*compact_pixels >> 4) & 0x01 ? 0U : 255U;
        *pixels++ = (*compact_pixels >> 3) & 0x01 ? 0U : 255U;
        *pixels++ = (*compact_pixels >> 2) & 0x01 ? 0U : 255U;
        *pixels++ = (*compact_pixels >> 1) & 0x01 ? 0U : 255U;
        *pixels++ = (*compact_pixels >> 0) & 0x01 ? 0U : 255U;
        break;
      }
      case 2: {
        CheckNumberPixels(4);
        *pixels++ = (*compact_pixels >> 6) & 0x03;
        *pixels++ = (*compact_pixels >> 4) & 0x03;
        *pixels++ = (*compact_pixels >> 2) & 0x03;
        *pixels++ = (*compact_pixels & 0x03) & 0x03;
        break;
      }
      case 4: {
        CheckNumberPixels(2);
        *pixels++ = (*compact_pixels >> 4) & 0xff;
        *pixels++ = (*compact_pixels & 0x0f) & 0xff;
        break;
      }
      default: {
        CheckNumberPixels(1);
        *pixels++ = (*compact_pixels);
        break;
      }
      }
      CheckNumberCompactPixels;
      compact_pixels++;
    }
  }
  return (ts);
}