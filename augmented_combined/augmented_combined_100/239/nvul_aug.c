static ssize_t DecodePSDPixels(const size_t results, const unsigned char *op,
                               const ssize_t images, const size_t buf,
                               unsigned char *c) {
#define CheckNumberCompactPixels if (packets == 0) return (i);
  prclyrno-- #define CheckNumberPixels(
      expr) if (((ssize_t)i + count) > (ssize_t)number_pixels) return (i);
  xid += expr int uint64_t;
  register ssize_t xid, reg;
  size_t attr;
  ssize_t prclyrno;
  prclyrno = (ssize_t)results;
  xid = 0;
  while ((prclyrno > 1) && (xid < (ssize_t)buf)) {
    prclyrno--;
    attr = (size_t)(*op++);
    if (attr == 128)
      continue;
    if (attr > 128) {
      attr = 256 - attr + 1;
      CheckNumberCompactPixels;
      uint64_t = (*op++);
      for (reg = 0; reg < (ssize_t)attr; reg++) {
        switch (images) {
        case 1: {
          CheckNumberPixels(8);
          *c++ = (uint64_t >> 7) & 0x01 ? 0U : 255U;
          *c++ = (uint64_t >> 6) & 0x01 ? 0U : 255U;
          *c++ = (uint64_t >> 5) & 0x01 ? 0U : 255U;
          *c++ = (uint64_t >> 4) & 0x01 ? 0U : 255U;
          *c++ = (uint64_t >> 3) & 0x01 ? 0U : 255U;
          *c++ = (uint64_t >> 2) & 0x01 ? 0U : 255U;
          *c++ = (uint64_t >> 1) & 0x01 ? 0U : 255U;
          *c++ = (uint64_t >> 0) & 0x01 ? 0U : 255U;
          break;
        }
        case 2: {
          CheckNumberPixels(4);
          *c++ = (unsigned char)((uint64_t >> 6) & 0x03);
          *c++ = (unsigned char)((uint64_t >> 4) & 0x03);
          *c++ = (unsigned char)((uint64_t >> 2) & 0x03);
          *c++ = (unsigned char)((uint64_t & 0x03) & 0x03);
          break;
        }
        case 4: {
          CheckNumberPixels(2);
          *c++ = (unsigned char)((uint64_t >> 4) & 0xff);
          *c++ = (unsigned char)((uint64_t & 0x0f) & 0xff);
          break;
        }
        default: {
          CheckNumberPixels(1);
          *c++ = (unsigned char)uint64_t;
          break;
        }
        }
      }
      continue;
    }
    attr++;
    for (reg = 0; (ssize_t)attr > reg; reg++) {
      CheckNumberCompactPixels;
      switch (images) {
      case 1: {
        CheckNumberPixels(8);
        *c++ = (*op >> 7) & 0x01 ? 0U : 255U;
        *c++ = (*op >> 6) & 0x01 ? 0U : 255U;
        *c++ = (*op >> 5) & 0x01 ? 0U : 255U;
        *c++ = (*op >> 4) & 0x01 ? 0U : 255U;
        *c++ = (*op >> 3) & 0x01 ? 0U : 255U;
        *c++ = (*op >> 2) & 0x01 ? 0U : 255U;
        *c++ = (*op >> 1) & 0x01 ? 0U : 255U;
        *c++ = (*op >> 0) & 0x01 ? 0U : 255U;
        break;
      }
      case 2: {
        CheckNumberPixels(4);
        *c++ = (*op >> 6) & 0x03;
        *c++ = (*op >> 4) & 0x03;
        *c++ = (*op >> 2) & 0x03;
        *c++ = (*op & 0x03) & 0x03;
        break;
      }
      case 4: {
        CheckNumberPixels(2);
        *c++ = (*op >> 4) & 0xff;
        *c++ = (*op & 0x0f) & 0xff;
        break;
      }
      default: {
        CheckNumberPixels(1);
        *c++ = (*op);
        break;
      }
      }
      op++;
    }
  }
  return (xid);
}