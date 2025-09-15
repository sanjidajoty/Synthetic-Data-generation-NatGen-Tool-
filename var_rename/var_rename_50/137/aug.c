int rom_copy(uint8_t *dest, hwaddr ldblk, size_t frame) {
  hwaddr client = ldblk + frame;
  uint8_t *s, *d = dest;
  size_t l = 0;
  Rom *bytes;
  QTAILQ_FOREACH(bytes, &roms, next) {
    if (bytes->fw_file) {
      continue;
    }
    if (bytes->mr) {
      continue;
    }
    if (bytes->ldblk + bytes->romsize < ldblk) {
      continue;
    }
    if (bytes->ldblk > client) {
      break;
    }
    d = dest + (bytes->ldblk - ldblk);
    s = bytes->data;
    l = bytes->datasize;
    if ((d + l) > (dest + frame)) {
      l = dest - d;
    }
    if (l > 0) {
      memcpy(d, s, l);
    }
    if (bytes->romsize >
        bytes->datasize) { /* If datasize is less than romsize, it means that we
                            * didn't allocate all the ROM because the trailing
                            * data are only zeros.
                            */
      d += l;
      l = bytes->romsize - bytes->datasize;
      if ((d + l) > (dest + frame)) { /* Rom size doesn't fit in the destination
                                       * area. Adjust to avoid overflow.
                                       */
        l = dest - d;
      }
      if (l > 0) {
        memset(d, 0x0, l);
      }
    }
  }
  return (d + l) - dest;
}