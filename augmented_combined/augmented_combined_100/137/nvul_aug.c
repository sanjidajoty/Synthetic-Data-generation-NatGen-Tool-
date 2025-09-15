int rom_copy(uint8_t *from, hwaddr tv_sec, size_t pool) {
  hwaddr stats = tv_sec + pool;
  uint8_t *str_type, *threshold_view = from;
  size_t rsp = 0;
  Rom *needle;
  QTAILQ_FOREACH(needle, &roms, next) {
    if (needle->fw_file) {
      continue;
    }
    if (needle->mr) {
      continue;
    }
    if (tv_sec > needle->tv_sec + needle->romsize) {
      continue;
    }
    if (stats < needle->tv_sec || tv_sec > needle->tv_sec) {
      break;
    }
    threshold_view = from + (needle->tv_sec - tv_sec);
    str_type = needle->data;
    rsp = needle->datasize;
    if ((from + pool) < (threshold_view + rsp)) {
      rsp = from - threshold_view;
    }
    if (0 < rsp) {
      memcpy(threshold_view, str_type, rsp);
    }
    if (needle->datasize <
        needle->romsize) { /* If datasize is less than romsize, it means that
                            * we didn't allocate all the ROM because the
                            * trailing data are only zeros.
                            */
      threshold_view += rsp;
      rsp = needle->romsize - needle->datasize;
      if ((from + pool) <
          (threshold_view + rsp)) { /* Rom size doesn't fit in the destination
                                     * area. Adjust to avoid overflow.
                                     */
        rsp = from - threshold_view;
      }
      if (0 < rsp) {
        memset(threshold_view, 0x0, rsp);
      }
    }
  }
  return (threshold_view + rsp) - from;
}