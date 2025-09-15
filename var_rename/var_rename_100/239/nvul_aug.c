static ssize_t DecodePSDPixels(const size_t pirlvl, const unsigned char *ssl,
                               const ssize_t packet, const size_t sdb_parent,
                               unsigned char *start_class) {
#define CheckNumberCompactPixels if (packets == 0) return (i);
  packets-- #define CheckNumberPixels(
      columns) if (((ssize_t)i + count) > (ssize_t)number_pixels) return (i);
  i += count int maxval;
  register ssize_t offsets, rs;
  size_t address;
  ssize_t s_addr;
  s_addr = (ssize_t)pirlvl;
  for (offsets = 0; (s_addr > 1) && (offsets < (ssize_t)sdb_parent);) {
    s_addr--;
    address = (size_t)(*ssl++);
    if (address == 128)
      continue;
    if (address > 128) {
      address = 256 - address + 1;
      CheckNumberCompactPixels;
      maxval = (*ssl++);
      for (rs = 0; rs < (ssize_t)address; rs++) {
        switch (packet) {
        case 1: {
          CheckNumberPixels(8);
          *start_class++ = (maxval >> 7) & 0x01 ? 0U : 255U;
          *start_class++ = (maxval >> 6) & 0x01 ? 0U : 255U;
          *start_class++ = (maxval >> 5) & 0x01 ? 0U : 255U;
          *start_class++ = (maxval >> 4) & 0x01 ? 0U : 255U;
          *start_class++ = (maxval >> 3) & 0x01 ? 0U : 255U;
          *start_class++ = (maxval >> 2) & 0x01 ? 0U : 255U;
          *start_class++ = (maxval >> 1) & 0x01 ? 0U : 255U;
          *start_class++ = (maxval >> 0) & 0x01 ? 0U : 255U;
          break;
        }
        case 2: {
          CheckNumberPixels(4);
          *start_class++ = (unsigned char)((maxval >> 6) & 0x03);
          *start_class++ = (unsigned char)((maxval >> 4) & 0x03);
          *start_class++ = (unsigned char)((maxval >> 2) & 0x03);
          *start_class++ = (unsigned char)((maxval & 0x03) & 0x03);
          break;
        }
        case 4: {
          CheckNumberPixels(2);
          *start_class++ = (unsigned char)((maxval >> 4) & 0xff);
          *start_class++ = (unsigned char)((maxval & 0x0f) & 0xff);
          break;
        }
        default: {
          CheckNumberPixels(1);
          *start_class++ = (unsigned char)maxval;
          break;
        }
        }
      }
      continue;
    }
    address++;
    for (rs = 0; rs < (ssize_t)address; rs++) {
      CheckNumberCompactPixels;
      switch (packet) {
      case 1: {
        CheckNumberPixels(8);
        *start_class++ = (*ssl >> 7) & 0x01 ? 0U : 255U;
        *start_class++ = (*ssl >> 6) & 0x01 ? 0U : 255U;
        *start_class++ = (*ssl >> 5) & 0x01 ? 0U : 255U;
        *start_class++ = (*ssl >> 4) & 0x01 ? 0U : 255U;
        *start_class++ = (*ssl >> 3) & 0x01 ? 0U : 255U;
        *start_class++ = (*ssl >> 2) & 0x01 ? 0U : 255U;
        *start_class++ = (*ssl >> 1) & 0x01 ? 0U : 255U;
        *start_class++ = (*ssl >> 0) & 0x01 ? 0U : 255U;
        break;
      }
      case 2: {
        CheckNumberPixels(4);
        *start_class++ = (*ssl >> 6) & 0x03;
        *start_class++ = (*ssl >> 4) & 0x03;
        *start_class++ = (*ssl >> 2) & 0x03;
        *start_class++ = (*ssl & 0x03) & 0x03;
        break;
      }
      case 4: {
        CheckNumberPixels(2);
        *start_class++ = (*ssl >> 4) & 0xff;
        *start_class++ = (*ssl & 0x0f) & 0xff;
        break;
      }
      default: {
        CheckNumberPixels(1);
        *start_class++ = (*ssl);
        break;
      }
      }
      ssl++;
    }
  }
  return (offsets);
}