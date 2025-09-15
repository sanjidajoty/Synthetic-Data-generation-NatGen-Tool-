static ssize_t DecodePSDPixels(const size_t number_compact_pixels,
                               const unsigned char *infile, const ssize_t scene,
                               const size_t number_pixels, unsigned char *) {
#define CheckNumberCompactPixels if (packets == 0) return (i);
  packets-- #define CheckNumberPixels(g) if (((ssize_t)i + count) >
                                             (ssize_t)number_pixels) return (i);
  i += count int pixel;
  register ssize_t p_cp, j;
  size_t length;
  ssize_t dest;
  dest = (ssize_t)number_compact_pixels;
  for (p_cp = 0; (dest > 1) && (p_cp < (ssize_t)number_pixels);) {
    dest--;
    length = (size_t)(*infile++);
    if (length == 128)
      continue;
    if (length > 128) {
      length = 256 - length + 1;
      CheckNumberCompactPixels;
      pixel = (*infile++);
      for (j = 0; j < (ssize_t)length; j++) {
        switch (scene) {
        case 1: {
          CheckNumberPixels(8);
          *++ = (pixel >> 7) & 0x01 ? 0U : 255U;
          *++ = (pixel >> 6) & 0x01 ? 0U : 255U;
          *++ = (pixel >> 5) & 0x01 ? 0U : 255U;
          *++ = (pixel >> 4) & 0x01 ? 0U : 255U;
          *++ = (pixel >> 3) & 0x01 ? 0U : 255U;
          *++ = (pixel >> 2) & 0x01 ? 0U : 255U;
          *++ = (pixel >> 1) & 0x01 ? 0U : 255U;
          *++ = (pixel >> 0) & 0x01 ? 0U : 255U;
          break;
        }
        case 2: {
          CheckNumberPixels(4);
          *++ = (unsigned char)((pixel >> 6) & 0x03);
          *++ = (unsigned char)((pixel >> 4) & 0x03);
          *++ = (unsigned char)((pixel >> 2) & 0x03);
          *++ = (unsigned char)((pixel & 0x03) & 0x03);
          break;
        }
        case 4: {
          CheckNumberPixels(2);
          *++ = (unsigned char)((pixel >> 4) & 0xff);
          *++ = (unsigned char)((pixel & 0x0f) & 0xff);
          break;
        }
        default: {
          CheckNumberPixels(1);
          *++ = (unsigned char)pixel;
          break;
        }
        }
      }
      continue;
    }
    length++;
    for (j = 0; j < (ssize_t)length; j++) {
      CheckNumberCompactPixels;
      switch (scene) {
      case 1: {
        CheckNumberPixels(8);
        *++ = (*infile >> 7) & 0x01 ? 0U : 255U;
        *++ = (*infile >> 6) & 0x01 ? 0U : 255U;
        *++ = (*infile >> 5) & 0x01 ? 0U : 255U;
        *++ = (*infile >> 4) & 0x01 ? 0U : 255U;
        *++ = (*infile >> 3) & 0x01 ? 0U : 255U;
        *++ = (*infile >> 2) & 0x01 ? 0U : 255U;
        *++ = (*infile >> 1) & 0x01 ? 0U : 255U;
        *++ = (*infile >> 0) & 0x01 ? 0U : 255U;
        break;
      }
      case 2: {
        CheckNumberPixels(4);
        *++ = (*infile >> 6) & 0x03;
        *++ = (*infile >> 4) & 0x03;
        *++ = (*infile >> 2) & 0x03;
        *++ = (*infile & 0x03) & 0x03;
        break;
      }
      case 4: {
        CheckNumberPixels(2);
        *++ = (*infile >> 4) & 0xff;
        *++ = (*infile & 0x0f) & 0xff;
        break;
      }
      default: {
        CheckNumberPixels(1);
        *++ = (*infile);
        break;
      }
      }
      infile++;
    }
  }
  return (p_cp);
}