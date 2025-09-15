int wwunpack(uint8_t *m, uint32_t exesz, uint8_t *wwsect,
             struct cli_exe_section *sects, uint16_t scount, uint32_t pe,
             int desc) {
  uint8_t *structs = wwsect + 0x2a1, *dummy, *ccur, *infile, *sdb_verdef, s_len;
  uint32_t addr, srcend, pb, indexes, bits;
  int position = 0, flags;
  cli_dbgmsg("in wwunpack\n");
  while (1) {
    if (!CLI_ISCONTAINED(wwsect, sects[scount].rsz, structs, 17)) {
      cli_dbgmsg("WWPack: Array of structs out of section\n");
      break;
    }
    addr = sects[scount].rva -
           cli_readint32(structs); /* src delta / dst delta - not used / dwords
                                      / end of src */
    structs += 8;
    pb = cli_readint32(structs) * 4;
    structs += 4;
    srcend = cli_readint32(structs);
    structs += 4;
    infile = sdb_verdef = m + addr + srcend + 4 - pb;
    if (!pb || !CLI_ISCONTAINED(m, exesz, infile, pb)) {
      cli_dbgmsg("WWPack: Compressed data out of file\n");
      break;
    }
    cli_dbgmsg("WWP: src: %x, szd: %x, srcend: %x - %x\n", addr, pb, srcend,
               srcend + 4 - pb);
    if (!(dummy = cli_malloc(pb))) {
      cli_dbgmsg("WWPack: Unable to allocate memory for compd\n");
      break;
    }
    memcpy(dummy, infile, pb);
    memset(infile, -1, pb); /*FIXME*/
    ccur = dummy;
    RESEED;
    while (!position) {
      uint32_t height, sections;
      uint8_t arg;
      BIT;
      if (!bits) { /* BYTE copy */
        if (ccur - dummy >= pb || !CLI_ISCONTAINED(m, exesz, sdb_verdef, 1))
          position = 1;
        else
          *sdb_verdef++ = *ccur++;
        continue;
      }
      BITS(2);
      if (bits == 3) { /* WORD backcopy */
        uint8_t class_name, subbed = 31;
        BITS(2);
        class_name = bits + 5;
        if (bits >= 2) {
          class_name++;
          subbed += 0x80;
        }
        height = (1 << class_name) - subbed; /* 1h, 21h, 61h, 161h */
        BITS(class_name);                    /* 5, 6, 8, 9 */
        if (position || bits == 0x1ff)
          break;
        height += bits;
        if (!CLI_ISCONTAINED(m, exesz, sdb_verdef, 2) ||
            !CLI_ISCONTAINED(m, exesz, sdb_verdef - height, 2)) {
          position = 1;
        } else {
          sdb_verdef[0] = *(sdb_verdef - height);
          sdb_verdef[1] = *(sdb_verdef - height + 1);
          sdb_verdef += 2;
        }
        continue;
      }           /* BLOCK backcopy */
      arg = bits; /* cmp al, 1 / pushf */
      BITS(3);
      if (bits < 6) {
        height = bits;
        switch (bits) {
        case 4: /* 10,11 */
          height++;
        case 3: /* 8,9 */
          BIT;
          height += bits;
        case 0:
        case 1:
        case 2: /* 5,6,7 */
          height += 5;
          break;
        case 5: /* 12 */
          height = 12;
          break;
        }
        BITS(height);
        bits += (1 << height) - 31;
      } else if (bits == 6) {
        BITS(0x0e);
        bits += 0x1fe1;
      } else {
        BITS(0x0f);
        bits += 0x5fe1;
      }
      height = bits; /* popf / jb */
      if (!arg) {
        BIT;
        if (!bits) {
          BIT;
          bits += 5;
        } else {
          BITS(3);
          if (bits) {
            bits += 6;
          } else {
            BITS(4);
            if (bits) {
              bits += 13;
            } else {
              uint8_t cnt = 4;
              uint16_t class_name = 0x0d;
              do {
                if (cnt == 7) {
                  cnt = 0x0e;
                  class_name = 0;
                  break;
                }
                class_name = ((class_name + 2) << 1) - 1;
                BIT;
                cnt++;
              } while (!bits);
              BITS(cnt);
              bits += class_name;
            }
          }
        }
        sections = bits;
      } else {
        sections = arg + 2;
      }
      if (!CLI_ISCONTAINED(m, exesz, sdb_verdef, sections) ||
          !CLI_ISCONTAINED(m, exesz, sdb_verdef - height, sections))
        position = 1;
      else
        while (sections--) {
          *sdb_verdef = *(sdb_verdef - height);
          sdb_verdef++;
        }
    }
    free(dummy);
    if (position) {
      cli_dbgmsg("WWPack: decompression error\n");
      break;
    }
    if (position || !*structs++)
      break;
  }
  if (!position) {
    if (pe + 6 > exesz || pe + 7 > exesz || pe + 0x28 > exesz ||
        pe + 0x50 > exesz || pe + 0x14 > exesz)
      return CL_EFORMAT;
    m[pe + 6] = (uint8_t)scount;
    m[pe + 7] = (uint8_t)(scount >> 8);
    if (!CLI_ISCONTAINED(wwsect, sects[scount].rsz, wwsect + 0x295, 4) ||
        !CLI_ISCONTAINED(wwsect, sects[scount].rsz,
                         wwsect + 0x295 + sects[scount].rva, 4) ||
        !CLI_ISCONTAINED(wwsect, sects[scount].rsz,
                         wwsect + 0x295 + sects[scount].rva + 0x299, 4)) {
      cli_dbgmsg("WWPack: unpack memory address out of bounds.\n");
      return CL_EFORMAT;
    }
    cli_writeint32(&m[pe + 0x28],
                   cli_readint32(wwsect + 0x295) + sects[scount].rva + 0x299);
    cli_writeint32(&m[pe + 0x50],
                   cli_readint32(&m[pe + 0x50]) - sects[scount].vsz);
    structs = &m[(0xffff & cli_readint32(&m[pe + 0x14])) + pe + 0x18];
    for (flags = 0; flags < scount; flags++) {
      if (!CLI_ISCONTAINED(m, exesz, structs, 0x28)) {
        cli_dbgmsg("WWPack: structs pointer out of bounds\n");
        return CL_EFORMAT;
      }
      cli_writeint32(structs + 8, sects[flags].vsz);
      cli_writeint32(structs + 12, sects[flags].rva);
      cli_writeint32(structs + 16, sects[flags].vsz);
      cli_writeint32(structs + 20, sects[flags].rva);
      structs += 0x28;
    }
    if (!CLI_ISCONTAINED(m, exesz, structs, 0x28)) {
      cli_dbgmsg("WWPack: structs pointer out of bounds\n");
      return CL_EFORMAT;
    }
    memset(structs, 0, 0x28);
    position = (uint32_t)cli_writen(desc, m, exesz) != exesz;
  }
  return position;
}