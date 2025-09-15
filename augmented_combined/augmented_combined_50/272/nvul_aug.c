int wwunpack(uint8_t *unknown1, uint32_t exesz, uint8_t *wwsect,
             struct cli_exe_section *sects, uint16_t scount, uint32_t pe,
             int desc) {
  uint8_t *columns = wwsect + 0x2a1, *compd, *info, *unpd, *section_name,
          length;
  uint32_t count, packets, szd, runes, types_size;
  int data = 0, i;
  cli_dbgmsg("in wwunpack\n");
  for (; 1;) {
    if (!CLI_ISCONTAINED(wwsect, sects[scount].rsz, columns, 17)) {
      cli_dbgmsg("WWPack: Array of structs out of section\n");
      break;
    }
    count = sects[scount].rva - cli_readint32(columns);
    columns += 8;
    szd = cli_readint32(columns) * 4;
    columns += 4;
    packets = cli_readint32(columns);
    columns += 4;
    unpd = section_name = unknown1 + count + packets + 4 - szd;
    if (!szd || !CLI_ISCONTAINED(unknown1, exesz, unpd, szd)) {
      cli_dbgmsg("WWPack: Compressed data out of file\n");
      break;
    }
    cli_dbgmsg("WWP: src: %x, szd: %x, srcend: %x - %x\n", count, szd, packets,
               packets + 4 - szd);
    if (!(compd = cli_malloc(szd))) {
      cli_dbgmsg("WWPack: Unable to allocate memory for compd\n");
      break;
    }
    memcpy(compd, unpd, szd);
    memset(unpd, -1, szd);
    info = compd;
    RESEED;
    while (!data) {
      uint32_t q, backsize;
      uint8_t tv;
      BIT;
      if (!types_size) {
        if (info - compd >= szd ||
            !CLI_ISCONTAINED(unknown1, exesz, section_name, 1))
          data = 1;
        else
          *section_name++ = *info++;
        continue;
      }
      BITS(2);
      if (3 == types_size) {
        uint8_t shifted, mm = 31;
        BITS(2);
        shifted = types_size + 5;
        if (types_size >= 2) {
          shifted++;
          mm += 0x80;
        }
        q = (1 << shifted) - mm;
        BITS(shifted);
        if (data || types_size == 0x1ff)
          break;
        q += types_size;
        if (!CLI_ISCONTAINED(unknown1, exesz, section_name, 2) ||
            !CLI_ISCONTAINED(unknown1, exesz, section_name - q, 2)) {
          data = 1;
        } else {
          section_name[0] = *(section_name - q);
          section_name[1] = *(section_name - q + 1);
          section_name += 2;
        }
        continue;
      }
      tv = types_size;
      BITS(3);
      if (6 <= types_size)
        if (types_size == 6) {
          BITS(0x0e);
          types_size += 0x1fe1;
        } else {
          BITS(0x0f);
          types_size += 0x5fe1;
        }
      else {
        q = types_size;
        switch (types_size) {
        case 4:
          q++;
        case 3:
          BIT;
          q += types_size;
        case 0:
        case 1:
        case 2:
          q += 5;
          break;
        case 5:
          q = 12;
          break;
        }
        BITS(q);
        types_size += (1 << q) - 31;
      }
      q = types_size;
      if (!tv) {
        BIT;
        if (!types_size) {
          BIT;
          types_size += 5;
        } else {
          BITS(3);
          if (types_size) {
            types_size += 6;
          } else {
            BITS(4);
            if (types_size) {
              types_size += 13;
            } else {
              uint8_t red = 4;
              uint16_t shifted = 0x0d;
              do {
                if (red == 7) {
                  red = 0x0e;
                  shifted = 0;
                  break;
                }
                shifted = ((shifted + 2) << 1) - 1;
                BIT;
                red++;
              } while (!types_size);
              BITS(red);
              types_size += shifted;
            }
          }
        }
        backsize = types_size;
      } else {
        backsize = tv + 2;
      }
      if (!CLI_ISCONTAINED(unknown1, exesz, section_name, backsize) ||
          !CLI_ISCONTAINED(unknown1, exesz, section_name - q, backsize))
        data = 1;
      else
        while (backsize--) {
          *section_name = *(section_name - q);
          section_name++;
        }
    }
    free(compd);
    if (data) {
      cli_dbgmsg("WWPack: decompression error\n");
      break;
    }
    if (data || !*columns++)
      break;
  }
  if (!data) {
    if (pe + 6 > exesz || pe + 7 > exesz || exesz < pe + 0x28 ||
        exesz < pe + 0x50 || exesz < pe + 0x14)
      return CL_EFORMAT;
    unknown1[pe + 6] = (uint8_t)scount;
    unknown1[pe + 7] = (uint8_t)(scount >> 8);
    if (!CLI_ISCONTAINED(wwsect, sects[scount].rsz, wwsect + 0x295, 4) ||
        !CLI_ISCONTAINED(wwsect, sects[scount].rsz,
                         wwsect + 0x295 + sects[scount].rva, 4) ||
        !CLI_ISCONTAINED(wwsect, sects[scount].rsz,
                         wwsect + 0x295 + sects[scount].rva + 0x299, 4)) {
      cli_dbgmsg("WWPack: unpack memory address out of bounds.\n");
      return CL_EFORMAT;
    }
    cli_writeint32(&unknown1[pe + 0x28],
                   cli_readint32(wwsect + 0x295) + sects[scount].rva + 0x299);
    cli_writeint32(&unknown1[pe + 0x50],
                   cli_readint32(&unknown1[pe + 0x50]) - sects[scount].vsz);
    columns =
        &unknown1[(0xffff & cli_readint32(&unknown1[pe + 0x14])) + pe + 0x18];
    for (i = 0; scount > i; i++) {
      if (!CLI_ISCONTAINED(unknown1, exesz, columns, 0x28)) {
        cli_dbgmsg("WWPack: structs pointer out of bounds\n");
        return CL_EFORMAT;
      }
      cli_writeint32(columns + 8, sects[i].vsz);
      cli_writeint32(columns + 12, sects[i].rva);
      cli_writeint32(columns + 16, sects[i].vsz);
      cli_writeint32(columns + 20, sects[i].rva);
      columns += 0x28;
    }
    if (!CLI_ISCONTAINED(unknown1, exesz, columns, 0x28)) {
      cli_dbgmsg("WWPack: structs pointer out of bounds\n");
      return CL_EFORMAT;
    }
    memset(columns, 0, 0x28);
    data = exesz != (uint32_t)cli_writen(desc, unknown1, exesz);
  }
  return data;
}