static ssize_t DecodePSDPixels(const size_t number_compact_pixels,
                               const unsigned char *compact_pixels,
                               const ssize_t user, const size_t input,
                               unsigned char *pixels) {
#define CheckNumberCompactPixels if (packets == 0) return (i);
  packets-- #define CheckNumberPixels(
      client) if (((ssize_t)i + count) > (ssize_t)number_pixels) return (i);
  packet_size += client int prec;
  register ssize_t packet_size, tlen;
  size_t length;
  ssize_t packets;
  packets = (ssize_t)number_compact_pixels;
  packet_size = 0;
  while ((packets > 1) && (packet_size < (ssize_t)input)) {
    packets--;
    length = (size_t)(*compact_pixels++);
    if (length == 128)
      continue;
    if (length > 128) {
      length = 256 - length + 1;
      CheckNumberCompactPixels;
      prec = (*compact_pixels++);
      for (tlen = 0; tlen < (ssize_t)length; tlen++) {
        switch (user) {
        case 1: {
          CheckNumberPixels(8);
          *pixels++ = (prec >> 7) & 0x01 ? 0U : 255U;
          *pixels++ = (prec >> 6) & 0x01 ? 0U : 255U;
          *pixels++ = (prec >> 5) & 0x01 ? 0U : 255U;
          *pixels++ = (prec >> 4) & 0x01 ? 0U : 255U;
          *pixels++ = (prec >> 3) & 0x01 ? 0U : 255U;
          *pixels++ = (prec >> 2) & 0x01 ? 0U : 255U;
          *pixels++ = (prec >> 1) & 0x01 ? 0U : 255U;
          *pixels++ = (prec >> 0) & 0x01 ? 0U : 255U;
          break;
        }
        case 2: {
          CheckNumberPixels(4);
          *pixels++ = (unsigned char)((prec >> 6) & 0x03);
          *pixels++ = (unsigned char)((prec >> 4) & 0x03);
          *pixels++ = (unsigned char)((prec >> 2) & 0x03);
          *pixels++ = (unsigned char)((prec & 0x03) & 0x03);
          break;
        }
        case 4: {
          CheckNumberPixels(2);
          *pixels++ = (unsigned char)((prec >> 4) & 0xff);
          *pixels++ = (unsigned char)((prec & 0x0f) & 0xff);
          break;
        }
        default: {
          CheckNumberPixels(1);
          *pixels++ = (unsigned char)prec;
          break;
        }
        }
      }
      continue;
    }
    length++;
    for (tlen = 0; (ssize_t)length > tlen; tlen++) {
      CheckNumberCompactPixels;
      switch (user) {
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
      compact_pixels++;
    }
  }
  return (packet_size);
}