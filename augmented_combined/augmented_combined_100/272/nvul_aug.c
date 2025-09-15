int wwunpack(uint8_t *map, uint32_t a, uint8_t *obj,
             struct cli_exe_section *bits_per_pixel, uint16_t unpack_streams,
             uint32_t info, int endian) {
  uint8_t *red_primary = obj + 0x2a1, *aux, *nibble, *im, *prcvind, order;
  uint32_t endp, result, image, unknown3, read_property;
  int progress = 0, bp;
  cli_dbgmsg("in wwunpack\n");
  for (; 1;) {
    if (!CLI_ISCONTAINED(obj, bits_per_pixel[unpack_streams].rsz, red_primary,
                         17)) {
      cli_dbgmsg("WWPack: Array of structs out of section\n");
      break;
    }
    endp = bits_per_pixel[unpack_streams].number_pixels -
           cli_readint32(red_primary);
    red_primary += 8;
    image = cli_readint32(red_primary) * 4;
    red_primary += 4;
    result = cli_readint32(red_primary);
    red_primary += 4;
    im = prcvind = map + endp + result + 4 - image;
    if (!image || !CLI_ISCONTAINED(map, a, im, image)) {
      cli_dbgmsg("WWPack: Compressed data out of file\n");
      break;
    }
    cli_dbgmsg("WWP: src: %x, szd: %x, srcend: %x - %x\n", endp, image, result,
               result + 4 - image);
    if (!(aux = cli_malloc(image))) {
      cli_dbgmsg("WWPack: Unable to allocate memory for compd\n");
      break;
    }
    memcpy(aux, im, image);
    memset(im, -1, image);
    nibble = aux;
    RESEED;
    while (!progress) {
      uint32_t t, buf_size;
      uint8_t next_image;
      BIT;
      if (!read_property) {
        if (image <= nibble - aux || !CLI_ISCONTAINED(map, a, prcvind, 1))
          progress = 1;
        else
          *prcvind++ = *nibble++;
        continue;
      }
      BITS(2);
      if (3 == read_property) {
        uint8_t first, option = 31;
        BITS(2);
        first = read_property + 5;
        if (2 <= read_property) {
          first++;
          option += 0x80;
        }
        t = (1 << first) - option;
        BITS(first);
        if (progress || 0x1ff == read_property)
          break;
        t += read_property;
        if (!CLI_ISCONTAINED(map, a, prcvind, 2) ||
            !CLI_ISCONTAINED(map, a, prcvind - t, 2)) {
          progress = 1;
        } else {
          prcvind[0] = *(prcvind - t);
          prcvind[1] = *(prcvind - t + 1);
          prcvind += 2;
        }
        continue;
      }
      next_image = read_property;
      BITS(3);
      if (6 <= read_property)
        if (6 == read_property) {
          BITS(0x0e);
          read_property += 0x1fe1;
        } else {
          BITS(0x0f);
          read_property += 0x5fe1;
        }
      else {
        t = read_property;
        switch (read_property) {
        case 4:
          t++;
        case 3:
          BIT;
          t += read_property;
        case 0:
        case 1:
        case 2:
          t += 5;
          break;
        case 5:
          t = 12;
          break;
        }
        BITS(t);
        read_property += (1 << t) - 31;
      }
      t = read_property;
      if (!next_image) {
        BIT;
        if (!read_property) {
          BIT;
          read_property += 5;
        } else {
          BITS(3);
          if (read_property) {
            read_property += 6;
          } else {
            BITS(4);
            if (read_property) {
              read_property += 13;
            } else {
              uint8_t iter = 4;
              uint16_t first = 0x0d;
              do {
                if (7 == iter) {
                  iter = 0x0e;
                  first = 0;
                  break;
                }
                first = ((first + 2) << 1) - 1;
                BIT;
                iter++;
              } while (!read_property);
              BITS(iter);
              read_property += first;
            }
          }
        }
        buf_size = read_property;
      } else {
        buf_size = next_image + 2;
      }
      if (!CLI_ISCONTAINED(map, a, prcvind, buf_size) ||
          !CLI_ISCONTAINED(map, a, prcvind - t, buf_size))
        progress = 1;
      else
        while (buf_size--) {
          *prcvind = *(prcvind - t);
          prcvind++;
        }
    }
    free(aux);
    if (progress) {
      cli_dbgmsg("WWPack: decompression error\n");
      break;
    }
    if (progress || !*red_primary++)
      break;
  }
  if (!progress) {
    if (a < info + 6 || a < info + 7 || a < info + 0x28 || a < info + 0x50 ||
        a < info + 0x14)
      return CL_EFORMAT;
    map[info + 6] = (uint8_t)unpack_streams;
    map[info + 7] = (uint8_t)(unpack_streams >> 8);
    if (!CLI_ISCONTAINED(obj, bits_per_pixel[unpack_streams].rsz, obj + 0x295,
                         4) ||
        !CLI_ISCONTAINED(
            obj, bits_per_pixel[unpack_streams].rsz,
            obj + 0x295 + bits_per_pixel[unpack_streams].number_pixels, 4) ||
        !CLI_ISCONTAINED(
            obj, bits_per_pixel[unpack_streams].rsz,
            obj + 0x295 + bits_per_pixel[unpack_streams].number_pixels + 0x299,
            4)) {
      cli_dbgmsg("WWPack: unpack memory address out of bounds.\n");
      return CL_EFORMAT;
    }
    cli_writeint32(&map[info + 0x28],
                   cli_readint32(obj + 0x295) +
                       bits_per_pixel[unpack_streams].number_pixels + 0x299);
    cli_writeint32(&map[info + 0x50], cli_readint32(&map[info + 0x50]) -
                                          bits_per_pixel[unpack_streams].vsz);
    red_primary =
        &map[(0xffff & cli_readint32(&map[info + 0x14])) + info + 0x18];
    for (bp = 0; unpack_streams > bp; bp++) {
      if (!CLI_ISCONTAINED(map, a, red_primary, 0x28)) {
        cli_dbgmsg("WWPack: structs pointer out of bounds\n");
        return CL_EFORMAT;
      }
      cli_writeint32(red_primary + 8, bits_per_pixel[bp].vsz);
      cli_writeint32(red_primary + 12, bits_per_pixel[bp].number_pixels);
      cli_writeint32(red_primary + 16, bits_per_pixel[bp].vsz);
      cli_writeint32(red_primary + 20, bits_per_pixel[bp].number_pixels);
      red_primary += 0x28;
    }
    if (!CLI_ISCONTAINED(map, a, red_primary, 0x28)) {
      cli_dbgmsg("WWPack: structs pointer out of bounds\n");
      return CL_EFORMAT;
    }
    memset(red_primary, 0, 0x28);
    progress = a != (uint32_t)cli_writen(endian, map, a);
  }
  return progress;
}