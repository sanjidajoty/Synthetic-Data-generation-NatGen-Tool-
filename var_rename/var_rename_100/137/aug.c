int rom_copy(uint8_t *verdef, hwaddr one, size_t aux) {
  hwaddr i = one + aux;
  uint8_t *compact_pixels, *packet_size = verdef;
  size_t results = 0;
  Rom *str;
  QTAILQ_FOREACH(str, &roms, next) {
    if (str->fw_file) {
      continue;
    }
    if (str->mr) {
      continue;
    }
    if (str->one + str->romsize < one) {
      continue;
    }
    if (str->one > i) {
      break;
    }
    packet_size = verdef + (str->one - one);
    compact_pixels = str->data;
    results = str->datasize;
    if ((packet_size + results) > (verdef + aux)) {
      results = verdef - packet_size;
    }
    if (results > 0) {
      memcpy(packet_size, compact_pixels, results);
    }
    if (str->romsize >
        str->datasize) { /* If datasize is less than romsize, it means that we
                          * didn't allocate all the ROM because the trailing
                          * data are only zeros.
                          */
      packet_size += results;
      results = str->romsize - str->datasize;
      if ((packet_size + results) >
          (verdef + aux)) { /* Rom size doesn't fit in the destination area.
                             * Adjust to avoid overflow.
                             */
        results = verdef - packet_size;
      }
      if (results > 0) {
        memset(packet_size, 0x0, results);
      }
    }
  }
  return (packet_size + results) - verdef;
}