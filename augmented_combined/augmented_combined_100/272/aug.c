int wwunpack(uint8_t *endp, uint32_t plane, uint8_t *prchind,
             struct cli_exe_section *pixel_value, uint16_t trx0,
             uint32_t scanline, int src_size) {
  uint8_t *metadata = prchind + 0x2a1, *rpy, *owner, *obj, *flush, level;
  uint32_t value, proc, in, version_number, methods;
  int class_name = 0, palette;
  cli_dbgmsg("in wwunpack\n");
  for (; 1;) {
    if (!CLI_ISCONTAINED(prchind, pixel_value[trx0].rsz, metadata, 17)) {
      cli_dbgmsg("WWPack: Array of structs out of section\n");
      break;
    }
    value = pixel_value[trx0].vda_next - cli_readint32(metadata);
    metadata += 8;
    in = cli_readint32(metadata) * 4;
    metadata += 4;
    proc = cli_readint32(metadata);
    metadata += 4;
    obj = flush = endp + value + proc + 4 - in;
    if (!in || !CLI_ISCONTAINED(endp, plane, obj, in)) {
      cli_dbgmsg("WWPack: Compressed data out of file\n");
      break;
    }
    cli_dbgmsg("WWP: src: %x, szd: %x, srcend: %x - %x\n", value, in, proc,
               proc + 4 - in);
    if (!(rpy = cli_malloc(in))) {
      cli_dbgmsg("WWPack: Unable to allocate memory for compd\n");
      break;
    }
    memcpy(rpy, obj, in);
    memset(obj, -1, in);
    owner = rpy;
    RESEED;
    while (!class_name) {
      uint32_t old_bit_depth, clone_info;
      uint8_t id;
      BIT;
      if (!methods) {
        if (in <= owner - rpy || !CLI_ISCONTAINED(endp, plane, flush, 1))
          class_name = 1;
        else
          *flush++ = *owner++;
        continue;
      }
      BITS(2);
      if (3 == methods) {
        uint8_t sdb, compno = 31;
        BITS(2);
        sdb = methods + 5;
        if (2 <= methods) {
          sdb++;
          compno += 0x80;
        }
        old_bit_depth = (1 << sdb) - compno;
        BITS(sdb);
        if (class_name || 0x1ff == methods)
          break;
        old_bit_depth += methods;
        if (!CLI_ISCONTAINED(endp, plane, flush, 2) ||
            !CLI_ISCONTAINED(endp, plane, flush - old_bit_depth, 2)) {
          class_name = 1;
        } else {
          flush[0] = *(flush - old_bit_depth);
          flush[1] = *(flush - old_bit_depth + 1);
          flush += 2;
        }
        continue;
      }
      id = methods;
      BITS(3);
      if (6 <= methods)
        if (6 == methods) {
          BITS(0x0e);
          methods += 0x1fe1;
        } else {
          BITS(0x0f);
          methods += 0x5fe1;
        }
      else {
        old_bit_depth = methods;
        switch (methods) {
        case 4:
          old_bit_depth++;
        case 3:
          BIT;
          old_bit_depth += methods;
        case 0:
        case 1:
        case 2:
          old_bit_depth += 5;
          break;
        case 5:
          old_bit_depth = 12;
          break;
        }
        BITS(old_bit_depth);
        methods += (1 << old_bit_depth) - 31;
      }
      old_bit_depth = methods;
      if (!id) {
        BIT;
        if (!methods) {
          BIT;
          methods += 5;
        } else {
          BITS(3);
          if (methods) {
            methods += 6;
          } else {
            BITS(4);
            if (methods) {
              methods += 13;
            } else {
              uint8_t cmd = 4;
              uint16_t sdb = 0x0d;
              do {
                if (7 == cmd) {
                  cmd = 0x0e;
                  sdb = 0;
                  break;
                }
                sdb = ((sdb + 2) << 1) - 1;
                BIT;
                cmd++;
              } while (!methods);
              BITS(cmd);
              methods += sdb;
            }
          }
        }
        clone_info = methods;
      } else {
        clone_info = id + 2;
      }
      if (!CLI_ISCONTAINED(endp, plane, flush, clone_info) ||
          !CLI_ISCONTAINED(endp, plane, flush - old_bit_depth, clone_info))
        class_name = 1;
      else
        while (clone_info--) {
          *flush = *(flush - old_bit_depth);
          flush++;
        }
    }
    free(rpy);
    if (class_name) {
      cli_dbgmsg("WWPack: decompression error\n");
      break;
    }
    if (class_name || !*metadata++)
      break;
  }
  if (!class_name) {
    if (plane < scanline + 6 || plane < scanline + 7 ||
        plane < scanline + 0x28 || plane < scanline + 0x50 ||
        plane < scanline + 0x14)
      return CL_EFORMAT;
    endp[scanline + 6] = (uint8_t)trx0;
    endp[scanline + 7] = (uint8_t)(trx0 >> 8);
    cli_writeint32(&endp[scanline + 0x28], cli_readint32(prchind + 0x295) +
                                               pixel_value[trx0].vda_next +
                                               0x299);
    cli_writeint32(&endp[scanline + 0x50],
                   cli_readint32(&endp[scanline + 0x50]) -
                       pixel_value[trx0].vsz);
    metadata = &endp[(0xffff & cli_readint32(&endp[scanline + 0x14])) +
                     scanline + 0x18];
    palette = 0;
    while (trx0 > palette) {
      if (!CLI_ISCONTAINED(endp, plane, metadata, 0x28)) {
        cli_dbgmsg("WWPack: structs pointer out of bounds\n");
        return CL_EFORMAT;
      }
      cli_writeint32(metadata + 8, pixel_value[palette].vsz);
      cli_writeint32(metadata + 12, pixel_value[palette].vda_next);
      cli_writeint32(metadata + 16, pixel_value[palette].vsz);
      cli_writeint32(metadata + 20, pixel_value[palette].vda_next);
      metadata += 0x28;
      palette++;
    }
    if (!CLI_ISCONTAINED(endp, plane, metadata, 0x28)) {
      cli_dbgmsg("WWPack: structs pointer out of bounds\n");
      return CL_EFORMAT;
    }
    memset(metadata, 0, 0x28);
    class_name = plane != (uint32_t)cli_writen(src_size, endp, plane);
  }
  return class_name;
}