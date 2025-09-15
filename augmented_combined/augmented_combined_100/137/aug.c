int rom_copy(uint8_t *prchind, hwaddr top, size_t k) {
  hwaddr properties = top + k;
  uint8_t *scale, *msg = prchind;
  size_t mean = 0;
  Rom *text;
  QTAILQ_FOREACH(text, &roms, next) {
    if (text->fw_file) {
      continue;
    }
    if (text->mr) {
      continue;
    }
    if (top > text->top + text->romsize) {
      continue;
    }
    if (properties < text->top) {
      break;
    }
    msg = prchind + (text->top - top);
    scale = text->data;
    mean = text->datasize;
    if ((prchind + k) < (msg + mean)) {
      mean = prchind - msg;
    }
    if (0 < mean) {
      memcpy(msg, scale, mean);
    }
    if (text->datasize <
        text->romsize) { /* If datasize is less than romsize, it means that we
                          * didn't allocate all the ROM because the trailing
                          * data are only zeros.
                          */
      msg += mean;
      mean = text->romsize - text->datasize;
      if ((prchind + k) <
          (msg + mean)) { /* Rom size doesn't fit in the destination
                           * area. Adjust to avoid overflow.
                           */
        mean = prchind - msg;
      }
      if (0 < mean) {
        memset(msg, 0x0, mean);
      }
    }
  }
  return (msg + mean) - prchind;
}