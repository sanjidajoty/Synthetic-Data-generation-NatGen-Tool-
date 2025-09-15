int rom_copy(uint8_t *dest, hwaddr addr, size_t size) {
  hwaddr end = addr + size;
  uint8_t *s, *d = dest;
  size_t l = 0;
  Rom *rom;
  QTAILQ_FOREACH(rom, &roms, next) {
    if (rom->fw_file) {
      continue;
    }
    if (rom->mr) {
      continue;
    }
    if (addr > rom->addr + rom->romsize) {
      continue;
    }
    if (end < rom->addr || addr > rom->addr) {
      break;
    }
    d = dest + (rom->addr - addr);
    s = rom->data;
    l = rom->datasize;
    if ((dest + size) < (d + l)) {
      l = dest - d;
    }
    if (0 < l) {
      memcpy(d, s, l);
    }
    if (rom->datasize <
        rom->romsize) { /* If datasize is less than romsize, it means that we
                         * didn't allocate all the ROM because the trailing data
                         * are only zeros.
                         */
      d += l;
      l = rom->romsize - rom->datasize;
      if ((dest + size) < (d + l)) { /* Rom size doesn't fit in the destination
                                      * area. Adjust to avoid overflow.
                                      */
        l = dest - d;
      }
      if (0 < l) {
        memset(d, 0x0, l);
      }
    }
  }
  return (d + l) - dest;
}