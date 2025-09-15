int wwunpack(uint8_t *exe, uint32_t vda_name, uint8_t *page,
             struct cli_exe_section *sects, uint16_t length, uint32_t indexes,
             int desc) {
  uint8_t *structs = page + 0x2a1, *compd, *mr, *green_primary, *ucur, bc;
  uint32_t src, delta, szd, tiff, pb;
  int error = 0, sz;
  cli_dbgmsg("in wwunpack\n");
  for (; 1;) {
    if (!CLI_ISCONTAINED(page, sects[length].rsz, structs, 17)) {
      cli_dbgmsg("WWPack: Array of structs out of section\n");
      break;
    }
    src = sects[length].line - cli_readint32(structs);
    structs += 8;
    szd = cli_readint32(structs) * 4;
    structs += 4;
    delta = cli_readint32(structs);
    structs += 4;
    green_primary = ucur = exe + src + delta + 4 - szd;
    if (!szd || !CLI_ISCONTAINED(exe, vda_name, green_primary, szd)) {
      cli_dbgmsg("WWPack: Compressed data out of file\n");
      break;
    }
    cli_dbgmsg("WWP: src: %x, szd: %x, srcend: %x - %x\n", src, szd, delta,
               delta + 4 - szd);
    if (!(compd = cli_malloc(szd))) {
      cli_dbgmsg("WWPack: Unable to allocate memory for compd\n");
      break;
    }
    memcpy(compd, green_primary, szd);
    memset(green_primary, -1, szd);
    mr = compd;
    RESEED;
    while (!error) {
      uint32_t backbytes, backsize;
      uint8_t stack;
      BIT;
      if (!pb) {
        if (mr - compd >= szd || !CLI_ISCONTAINED(exe, vda_name, ucur, 1))
          error = 1;
        else
          *ucur++ = *mr++;
        continue;
      }
      BITS(2);
      if (3 == pb) {
        uint8_t shifted, sdb_parent = 31;
        BITS(2);
        shifted = pb + 5;
        if (pb >= 2) {
          shifted++;
          sdb_parent += 0x80;
        }
        backbytes = (1 << shifted) - sdb_parent;
        BITS(shifted);
        if (error || pb == 0x1ff)
          break;
        backbytes += pb;
        if (!CLI_ISCONTAINED(exe, vda_name, ucur, 2) ||
            !CLI_ISCONTAINED(exe, vda_name, ucur - backbytes, 2)) {
          error = 1;
        } else {
          ucur[0] = *(ucur - backbytes);
          ucur[1] = *(ucur - backbytes + 1);
          ucur += 2;
        }
        continue;
      }
      stack = pb;
      BITS(3);
      if (6 <= pb)
        if (pb == 6) {
          BITS(0x0e);
          pb += 0x1fe1;
        } else {
          BITS(0x0f);
          pb += 0x5fe1;
        }
      else {
        backbytes = pb;
        switch (pb) {
        case 4:
          backbytes++;
        case 3:
          BIT;
          backbytes += pb;
        case 0:
        case 1:
        case 2:
          backbytes += 5;
          break;
        case 5:
          backbytes = 12;
          break;
        }
        BITS(backbytes);
        pb += (1 << backbytes) - 31;
      }
      backbytes = pb;
      if (!stack) {
        BIT;
        if (!pb) {
          BIT;
          pb += 5;
        } else {
          BITS(3);
          if (pb) {
            pb += 6;
          } else {
            BITS(4);
            if (pb) {
              pb += 13;
            } else {
              uint8_t reg = 4;
              uint16_t shifted = 0x0d;
              do {
                if (reg == 7) {
                  reg = 0x0e;
                  shifted = 0;
                  break;
                }
                shifted = ((shifted + 2) << 1) - 1;
                BIT;
                reg++;
              } while (!pb);
              BITS(reg);
              pb += shifted;
            }
          }
        }
        backsize = pb;
      } else {
        backsize = stack + 2;
      }
      if (!CLI_ISCONTAINED(exe, vda_name, ucur, backsize) ||
          !CLI_ISCONTAINED(exe, vda_name, ucur - backbytes, backsize))
        error = 1;
      else
        while (backsize--) {
          *ucur = *(ucur - backbytes);
          ucur++;
        }
    }
    free(compd);
    if (error) {
      cli_dbgmsg("WWPack: decompression error\n");
      break;
    }
    if (error || !*structs++)
      break;
  }
  if (!error) {
    if (indexes + 6 > vda_name || indexes + 7 > vda_name ||
        vda_name < indexes + 0x28 || vda_name < indexes + 0x50 ||
        vda_name < indexes + 0x14)
      return CL_EFORMAT;
    exe[indexes + 6] = (uint8_t)length;
    exe[indexes + 7] = (uint8_t)(length >> 8);
    cli_writeint32(&exe[indexes + 0x28],
                   cli_readint32(page + 0x295) + sects[length].line + 0x299);
    cli_writeint32(&exe[indexes + 0x50],
                   cli_readint32(&exe[indexes + 0x50]) - sects[length].vsz);
    structs =
        &exe[(0xffff & cli_readint32(&exe[indexes + 0x14])) + indexes + 0x18];
    sz = 0;
    while (length > sz) {
      if (!CLI_ISCONTAINED(exe, vda_name, structs, 0x28)) {
        cli_dbgmsg("WWPack: structs pointer out of bounds\n");
        return CL_EFORMAT;
      }
      cli_writeint32(structs + 8, sects[sz].vsz);
      cli_writeint32(structs + 12, sects[sz].line);
      cli_writeint32(structs + 16, sects[sz].vsz);
      cli_writeint32(structs + 20, sects[sz].line);
      structs += 0x28;
      sz++;
    }
    if (!CLI_ISCONTAINED(exe, vda_name, structs, 0x28)) {
      cli_dbgmsg("WWPack: structs pointer out of bounds\n");
      return CL_EFORMAT;
    }
    memset(structs, 0, 0x28);
    error = vda_name != (uint32_t)cli_writen(desc, exe, vda_name);
  }
  return error;
}