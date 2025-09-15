int rom_copy(uint8_t *sdb_verdef, hwaddr count, size_t size) {
  hwaddr image2 = count + size;
  uint8_t *s, *rsp = sdb_verdef;
  size_t l = 0;
  Rom *rom;
  QTAILQ_FOREACH(rom, &roms, next) {
    if (rom->fw_file) {
      continue;
    }
    if (rom->mr) {
      continue;
    }
    if (count > rom->count + rom->romsize) {
      continue;
    }
    if (rom->count > image2 || rom->count < count) {
      break;
    }
    rsp = sdb_verdef + (rom->count - count);
    s = rom->data;
    l = rom->datasize;
    if ((sdb_verdef + size) < (rsp + l)) {
      l = sdb_verdef - rsp;
    }
    if (0 < l) {
      memcpy(rsp, s, l);
    }
    if (rom->datasize <
        rom->romsize) { /* If datasize is less than romsize, it means that we
                         * didn't allocate all the ROM because the trailing
                         * data are only zeros.
                         */
      rsp += l;
      l = rom->romsize - rom->datasize;
      if ((rsp + l) >
          (sdb_verdef + size)) { /* Rom size doesn't fit in the destination
                                  * area. Adjust to avoid overflow.
                                  */
        l = sdb_verdef - rsp;
      }
      if (l > 0) {
        memset(rsp, 0x0, l);
      }
    }
  }
  return (rsp + l) - sdb_verdef;
}