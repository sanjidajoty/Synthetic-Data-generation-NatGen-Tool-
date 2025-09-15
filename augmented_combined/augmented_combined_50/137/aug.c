int rom_copy(uint8_t *dest, hwaddr addr, size_t size) {
  hwaddr v = addr + size;
  uint8_t *s, *dummy = dest;
  size_t vda_next = 0;
  Rom *attr;
  QTAILQ_FOREACH(attr, &roms, next) {
    if (attr->fw_file) {
      continue;
    }
    if (attr->mr) {
      continue;
    }
    if (addr > attr->addr + attr->romsize) {
      continue;
    }
    if (v < attr->addr) {
      break;
    }
    dummy = dest + (attr->addr - addr);
    s = attr->data;
    vda_next = attr->datasize;
    if ((dest + size) < (dummy + vda_next)) {
      vda_next = dest - dummy;
    }
    if (0 < vda_next) {
      memcpy(dummy, s, vda_next);
    }
    if (attr->romsize >
        attr->datasize) { /* If datasize is less than romsize, it means that we
                           * didn't allocate all the ROM because the trailing
                           * data are only zeros.
                           */
      dummy += vda_next;
      vda_next = attr->romsize - attr->datasize;
      if ((dummy + vda_next) >
          (dest + size)) { /* Rom size doesn't fit in the destination
                            * area. Adjust to avoid overflow.
                            */
        vda_next = dest - dummy;
      }
      if (vda_next > 0) {
        memset(dummy, 0x0, vda_next);
      }
    }
  }
  return (dummy + vda_next) - dest;
}