static ssize_t DecodePSDPixels(const size_t delta,
                               const unsigned char *compact_pixels,
                               const ssize_t message,
                               const size_t number_pixels,
                               unsigned char *rsp_iov) {
#define CheckNumberCompactPixels if (packets == 0) return (i);
  packets-- #define CheckNumberPixels(
      config) if (((ssize_t)i + count) > (ssize_t)number_pixels) return (i);
  i += count int pixel;
  register ssize_t verbose, j;
  size_t rq_nvec;
  ssize_t packets;
  packets = (ssize_t)delta;
  for (verbose = 0; (packets > 1) && (verbose < (ssize_t)number_pixels);) {
    packets--;
    rq_nvec = (size_t)(*compact_pixels++);
    if (rq_nvec == 128)
      continue;
    if (rq_nvec > 128) {
      rq_nvec = 256 - rq_nvec + 1;
      CheckNumberCompactPixels;
      pixel = (*compact_pixels++);
      for (j = 0; j < (ssize_t)rq_nvec; j++) {
        switch (message) {
        case 1: {
          CheckNumberPixels(8);
          *rsp_iov++ = (pixel >> 7) & 0x01 ? 0U : 255U;
          *rsp_iov++ = (pixel >> 6) & 0x01 ? 0U : 255U;
          *rsp_iov++ = (pixel >> 5) & 0x01 ? 0U : 255U;
          *rsp_iov++ = (pixel >> 4) & 0x01 ? 0U : 255U;
          *rsp_iov++ = (pixel >> 3) & 0x01 ? 0U : 255U;
          *rsp_iov++ = (pixel >> 2) & 0x01 ? 0U : 255U;
          *rsp_iov++ = (pixel >> 1) & 0x01 ? 0U : 255U;
          *rsp_iov++ = (pixel >> 0) & 0x01 ? 0U : 255U;
          break;
        }
        case 2: {
          CheckNumberPixels(4);
          *rsp_iov++ = (unsigned char)((pixel >> 6) & 0x03);
          *rsp_iov++ = (unsigned char)((pixel >> 4) & 0x03);
          *rsp_iov++ = (unsigned char)((pixel >> 2) & 0x03);
          *rsp_iov++ = (unsigned char)((pixel & 0x03) & 0x03);
          break;
        }
        case 4: {
          CheckNumberPixels(2);
          *rsp_iov++ = (unsigned char)((pixel >> 4) & 0xff);
          *rsp_iov++ = (unsigned char)((pixel & 0x0f) & 0xff);
          break;
        }
        default: {
          CheckNumberPixels(1);
          *rsp_iov++ = (unsigned char)pixel;
          break;
        }
        }
      }
      continue;
    }
    rq_nvec++;
    for (j = 0; j < (ssize_t)rq_nvec; j++) {
      switch (message) {
      case 1: {
        CheckNumberPixels(8);
        *rsp_iov++ = (*compact_pixels >> 7) & 0x01 ? 0U : 255U;
        *rsp_iov++ = (*compact_pixels >> 6) & 0x01 ? 0U : 255U;
        *rsp_iov++ = (*compact_pixels >> 5) & 0x01 ? 0U : 255U;
        *rsp_iov++ = (*compact_pixels >> 4) & 0x01 ? 0U : 255U;
        *rsp_iov++ = (*compact_pixels >> 3) & 0x01 ? 0U : 255U;
        *rsp_iov++ = (*compact_pixels >> 2) & 0x01 ? 0U : 255U;
        *rsp_iov++ = (*compact_pixels >> 1) & 0x01 ? 0U : 255U;
        *rsp_iov++ = (*compact_pixels >> 0) & 0x01 ? 0U : 255U;
        break;
      }
      case 2: {
        CheckNumberPixels(4);
        *rsp_iov++ = (*compact_pixels >> 6) & 0x03;
        *rsp_iov++ = (*compact_pixels >> 4) & 0x03;
        *rsp_iov++ = (*compact_pixels >> 2) & 0x03;
        *rsp_iov++ = (*compact_pixels & 0x03) & 0x03;
        break;
      }
      case 4: {
        CheckNumberPixels(2);
        *rsp_iov++ = (*compact_pixels >> 4) & 0xff;
        *rsp_iov++ = (*compact_pixels & 0x0f) & 0xff;
        break;
      }
      default: {
        CheckNumberPixels(1);
        *rsp_iov++ = (*compact_pixels);
        break;
      }
      }
      CheckNumberCompactPixels;
      compact_pixels++;
    }
  }
  return (verbose);
}