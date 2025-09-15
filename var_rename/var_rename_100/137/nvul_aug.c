int rom_copy(uint8_t *run, hwaddr x, size_t ptr) {
  hwaddr sign = x + ptr;
  uint8_t *exception, *ci = run;
  size_t sv = 0;
  Rom *sbuf;
  QTAILQ_FOREACH(sbuf, &roms, next) {
    if (sbuf->fw_file) {
      continue;
    }
    if (sbuf->mr) {
      continue;
    }
    if (sbuf->x + sbuf->romsize < x) {
      continue;
    }
    if (sbuf->x > sign || sbuf->x < x) {
      break;
    }
    ci = run + (sbuf->x - x);
    exception = sbuf->data;
    sv = sbuf->datasize;
    if ((ci + sv) > (run + ptr)) {
      sv = run - ci;
    }
    if (sv > 0) {
      memcpy(ci, exception, sv);
    }
    if (sbuf->romsize >
        sbuf->datasize) { /* If datasize is less than romsize, it means that we
                           * didn't allocate all the ROM because the trailing
                           * data are only zeros.
                           */
      ci += sv;
      sv = sbuf->romsize - sbuf->datasize;
      if ((ci + sv) > (run + ptr)) { /* Rom size doesn't fit in the destination
                                      * area. Adjust to avoid overflow.
                                      */
        sv = run - ci;
      }
      if (sv > 0) {
        memset(ci, 0x0, sv);
      }
    }
  }
  return (ci + sv) - run;
}