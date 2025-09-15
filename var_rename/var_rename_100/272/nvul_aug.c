int wwunpack(uint8_t *y0, uint32_t ic, uint8_t *file,
             struct cli_exe_section *res, uint16_t pirlvl, uint32_t uint64_t,
             int exception) {
  uint8_t *data = file + 0x2a1, *diff, *clone_info, *nc, *avctx, position;
  uint32_t compression, columns, q, needle, metadata;
  int t2 = 0, c;
  cli_dbgmsg("in wwunpack\n");
  while (1) {
    if (!CLI_ISCONTAINED(file, res[pirlvl].rsz, data, 17)) {
      cli_dbgmsg("WWPack: Array of structs out of section\n");
      break;
    }
    compression =
        res[pirlvl].quantum -
        cli_readint32(
            data); /* src delta / dst delta - not used / dwords / end of src */
    data += 8;
    q = cli_readint32(data) * 4;
    data += 4;
    columns = cli_readint32(data);
    data += 4;
    nc = avctx = y0 + compression + columns + 4 - q;
    if (!q || !CLI_ISCONTAINED(y0, ic, nc, q)) {
      cli_dbgmsg("WWPack: Compressed data out of file\n");
      break;
    }
    cli_dbgmsg("WWP: src: %x, szd: %x, srcend: %x - %x\n", compression, q,
               columns, columns + 4 - q);
    if (!(diff = cli_malloc(q))) {
      cli_dbgmsg("WWPack: Unable to allocate memory for compd\n");
      break;
    }
    memcpy(diff, nc, q);
    memset(nc, -1, q); /*FIXME*/
    clone_info = diff;
    RESEED;
    while (!t2) {
      uint32_t resp, compact_pixels;
      uint8_t path;
      BIT;
      if (!metadata) { /* BYTE copy */
        if (clone_info - diff >= q || !CLI_ISCONTAINED(y0, ic, avctx, 1))
          t2 = 1;
        else
          *avctx++ = *clone_info++;
        continue;
      }
      BITS(2);
      if (metadata == 3) { /* WORD backcopy */
        uint8_t proceed, proc = 31;
        BITS(2);
        proceed = metadata + 5;
        if (metadata >= 2) {
          proceed++;
          proc += 0x80;
        }
        resp = (1 << proceed) - proc; /* 1h, 21h, 61h, 161h */
        BITS(proceed);                /* 5, 6, 8, 9 */
        if (t2 || metadata == 0x1ff)
          break;
        resp += metadata;
        if (!CLI_ISCONTAINED(y0, ic, avctx, 2) ||
            !CLI_ISCONTAINED(y0, ic, avctx - resp, 2)) {
          t2 = 1;
        } else {
          avctx[0] = *(avctx - resp);
          avctx[1] = *(avctx - resp + 1);
          avctx += 2;
        }
        continue;
      }                /* BLOCK backcopy */
      path = metadata; /* cmp al, 1 / pushf */
      BITS(3);
      if (metadata < 6) {
        resp = metadata;
        switch (metadata) {
        case 4: /* 10,11 */
          resp++;
        case 3: /* 8,9 */
          BIT;
          resp += metadata;
        case 0:
        case 1:
        case 2: /* 5,6,7 */
          resp += 5;
          break;
        case 5: /* 12 */
          resp = 12;
          break;
        }
        BITS(resp);
        metadata += (1 << resp) - 31;
      } else if (metadata == 6) {
        BITS(0x0e);
        metadata += 0x1fe1;
      } else {
        BITS(0x0f);
        metadata += 0x5fe1;
      }
      resp = metadata; /* popf / jb */
      if (!path) {
        BIT;
        if (!metadata) {
          BIT;
          metadata += 5;
        } else {
          BITS(3);
          if (metadata) {
            metadata += 6;
          } else {
            BITS(4);
            if (metadata) {
              metadata += 13;
            } else {
              uint8_t rc = 4;
              uint16_t proceed = 0x0d;
              do {
                if (rc == 7) {
                  rc = 0x0e;
                  proceed = 0;
                  break;
                }
                proceed = ((proceed + 2) << 1) - 1;
                BIT;
                rc++;
              } while (!metadata);
              BITS(rc);
              metadata += proceed;
            }
          }
        }
        compact_pixels = metadata;
      } else {
        compact_pixels = path + 2;
      }
      if (!CLI_ISCONTAINED(y0, ic, avctx, compact_pixels) ||
          !CLI_ISCONTAINED(y0, ic, avctx - resp, compact_pixels))
        t2 = 1;
      else
        while (compact_pixels--) {
          *avctx = *(avctx - resp);
          avctx++;
        }
    }
    free(diff);
    if (t2) {
      cli_dbgmsg("WWPack: decompression error\n");
      break;
    }
    if (t2 || !*data++)
      break;
  }
  if (!t2) {
    if (uint64_t + 6 > ic || uint64_t + 7 > ic || uint64_t + 0x28 > ic ||
        uint64_t + 0x50 > ic || uint64_t + 0x14 > ic)
      return CL_EFORMAT;
    y0[uint64_t + 6] = (uint8_t)pirlvl;
    y0[uint64_t + 7] = (uint8_t)(pirlvl >> 8);
    if (!CLI_ISCONTAINED(file, res[pirlvl].rsz, file + 0x295, 4) ||
        !CLI_ISCONTAINED(file, res[pirlvl].rsz,
                         file + 0x295 + res[pirlvl].quantum, 4) ||
        !CLI_ISCONTAINED(file, res[pirlvl].rsz,
                         file + 0x295 + res[pirlvl].quantum + 0x299, 4)) {
      cli_dbgmsg("WWPack: unpack memory address out of bounds.\n");
      return CL_EFORMAT;
    }
    cli_writeint32(&y0[uint64_t + 0x28],
                   cli_readint32(file + 0x295) + res[pirlvl].quantum + 0x299);
    cli_writeint32(&y0[uint64_t + 0x50],
                   cli_readint32(&y0[uint64_t + 0x50]) - res[pirlvl].vsz);
    data =
        &y0[(0xffff & cli_readint32(&y0[uint64_t + 0x14])) + uint64_t + 0x18];
    for (c = 0; c < pirlvl; c++) {
      if (!CLI_ISCONTAINED(y0, ic, data, 0x28)) {
        cli_dbgmsg("WWPack: structs pointer out of bounds\n");
        return CL_EFORMAT;
      }
      cli_writeint32(data + 8, res[c].vsz);
      cli_writeint32(data + 12, res[c].quantum);
      cli_writeint32(data + 16, res[c].vsz);
      cli_writeint32(data + 20, res[c].quantum);
      data += 0x28;
    }
    if (!CLI_ISCONTAINED(y0, ic, data, 0x28)) {
      cli_dbgmsg("WWPack: structs pointer out of bounds\n");
      return CL_EFORMAT;
    }
    memset(data, 0, 0x28);
    t2 = (uint32_t)cli_writen(exception, y0, ic) != ic;
  }
  return t2;
}