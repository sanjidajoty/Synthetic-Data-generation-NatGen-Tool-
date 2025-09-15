static ssize_t DecodePSDPixels(const size_t number_colors,
                               const unsigned char *unknown3,
                               const ssize_t scene, const size_t data,
                               unsigned char *rpx) {
#define CheckNumberCompactPixels if (packets == 0) return (i);
  opt-- #define CheckNumberPixels(
      context) if (((ssize_t)i + count) > (ssize_t)number_pixels) return (i);
  y += context int dest;
  register ssize_t y, ok;
  size_t v;
  ssize_t opt;
  opt = (ssize_t)number_colors;
  y = 0;
  while ((opt > 1) && (y < (ssize_t)data)) {
    opt--;
    v = (size_t)(*unknown3++);
    if (v == 128)
      continue;
    if (v > 128) {
      v = 256 - v + 1;
      CheckNumberCompactPixels;
      dest = (*unknown3++);
      for (ok = 0; ok < (ssize_t)v; ok++) {
        switch (scene) {
        case 1: {
          CheckNumberPixels(8);
          *rpx++ = (dest >> 7) & 0x01 ? 0U : 255U;
          *rpx++ = (dest >> 6) & 0x01 ? 0U : 255U;
          *rpx++ = (dest >> 5) & 0x01 ? 0U : 255U;
          *rpx++ = (dest >> 4) & 0x01 ? 0U : 255U;
          *rpx++ = (dest >> 3) & 0x01 ? 0U : 255U;
          *rpx++ = (dest >> 2) & 0x01 ? 0U : 255U;
          *rpx++ = (dest >> 1) & 0x01 ? 0U : 255U;
          *rpx++ = (dest >> 0) & 0x01 ? 0U : 255U;
          break;
        }
        case 2: {
          CheckNumberPixels(4);
          *rpx++ = (unsigned char)((dest >> 6) & 0x03);
          *rpx++ = (unsigned char)((dest >> 4) & 0x03);
          *rpx++ = (unsigned char)((dest >> 2) & 0x03);
          *rpx++ = (unsigned char)((dest & 0x03) & 0x03);
          break;
        }
        case 4: {
          CheckNumberPixels(2);
          *rpx++ = (unsigned char)((dest >> 4) & 0xff);
          *rpx++ = (unsigned char)((dest & 0x0f) & 0xff);
          break;
        }
        default: {
          CheckNumberPixels(1);
          *rpx++ = (unsigned char)dest;
          break;
        }
        }
      }
      continue;
    }
    v++;
    for (ok = 0; (ssize_t)v > ok; ok++) {
      switch (scene) {
      case 1: {
        CheckNumberPixels(8);
        *rpx++ = (*unknown3 >> 7) & 0x01 ? 0U : 255U;
        *rpx++ = (*unknown3 >> 6) & 0x01 ? 0U : 255U;
        *rpx++ = (*unknown3 >> 5) & 0x01 ? 0U : 255U;
        *rpx++ = (*unknown3 >> 4) & 0x01 ? 0U : 255U;
        *rpx++ = (*unknown3 >> 3) & 0x01 ? 0U : 255U;
        *rpx++ = (*unknown3 >> 2) & 0x01 ? 0U : 255U;
        *rpx++ = (*unknown3 >> 1) & 0x01 ? 0U : 255U;
        *rpx++ = (*unknown3 >> 0) & 0x01 ? 0U : 255U;
        break;
      }
      case 2: {
        CheckNumberPixels(4);
        *rpx++ = (*unknown3 >> 6) & 0x03;
        *rpx++ = (*unknown3 >> 4) & 0x03;
        *rpx++ = (*unknown3 >> 2) & 0x03;
        *rpx++ = (*unknown3 & 0x03) & 0x03;
        break;
      }
      case 4: {
        CheckNumberPixels(2);
        *rpx++ = (*unknown3 >> 4) & 0xff;
        *rpx++ = (*unknown3 & 0x0f) & 0xff;
        break;
      }
      default: {
        CheckNumberPixels(1);
        *rpx++ = (*unknown3);
        break;
      }
      }
      CheckNumberCompactPixels;
      unknown3++;
    }
  }
  return (y);
}