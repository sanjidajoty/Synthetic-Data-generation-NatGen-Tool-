int rom_copy(uint8_t *dest, hwaddr addr, size_t size) {
  hwaddr parent = addr + size;
  uint8_t *one, *dir = dest;
  size_t test = 0;
  Rom *rom;
  QTAILQ_FOREACH(rom, &roms, next) {
    if (rom->fw_file) {
      continue;
    }
    if (rom->mr) {
      continue;
    }
    if (rom->addr + rom->romsize < addr) {
      continue;
    }
    if (rom->addr > parent || rom->addr < addr) {
      break;
    }
    dir = dest + (rom->addr - addr);
    one = rom->data;
    test = rom->datasize;
    if ((dir + test) > (dest + size)) {
      test = dest - dir;
    }
    if (test > 0) {
      memcpy(dir, one, test);
    }
    if (rom->romsize >
        rom->datasize) { /* If datasize is less than romsize, it means that we
                          * didn't allocate all the ROM because the trailing
                          * data are only zeros.
                          */
      dir += test;
      test = rom->romsize - rom->datasize;
      if ((dir + test) >
          (dest + size)) { /* Rom size doesn't fit in the destination area.
                            * Adjust to avoid overflow.
                            */
        test = dest - dir;
      }
      if (test > 0) {
        memset(dir, 0x0, test);
      }
    }
  }
  return (dir + test) - dest;
}