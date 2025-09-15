int wwunpack(uint8_t *c, uint32_t sin_family, uint8_t *ret,
             struct cli_exe_section *sects, uint16_t scount, uint32_t pe,
             int desc) {
  uint8_t *vda_next = ret + 0x2a1, *compd, *ccur, *owner, *opacity, bc;
  uint32_t endian, signature, passwd, st, bits;
  int error = 0, i;
  cli_dbgmsg("in wwunpack\n");
  while (1) {
    if (!CLI_ISCONTAINED(ret, sects[scount].rsz, vda_next, 17)) {
      cli_dbgmsg("WWPack: Array of structs out of section\n");
      break;
    }
    endian = sects[scount].sdb_parent -
             cli_readint32(vda_next); /* src delta / dst delta - not used /
                                         dwords / end of src */
    vda_next += 8;
    passwd = cli_readint32(vda_next) * 4;
    vda_next += 4;
    signature = cli_readint32(vda_next);
    vda_next += 4;
    owner = opacity = c + endian + signature + 4 - passwd;
    if (!passwd || !CLI_ISCONTAINED(c, sin_family, owner, passwd)) {
      cli_dbgmsg("WWPack: Compressed data out of file\n");
      break;
    }
    cli_dbgmsg("WWP: src: %x, szd: %x, srcend: %x - %x\n", endian, passwd,
               signature, signature + 4 - passwd);
    if (!(compd = cli_malloc(passwd))) {
      cli_dbgmsg("WWPack: Unable to allocate memory for compd\n");
      break;
    }
    memcpy(compd, owner, passwd);
    memset(owner, -1, passwd); /*FIXME*/
    ccur = compd;
    RESEED;
    while (!error) {
      uint32_t address, tmp;
      uint8_t saved;
      BIT;
      if (!bits) { /* BYTE copy */
        if (ccur - compd >= passwd ||
            !CLI_ISCONTAINED(c, sin_family, opacity, 1))
          error = 1;
        else
          *opacity++ = *ccur++;
        continue;
      }
      BITS(2);
      if (bits == 3) { /* WORD backcopy */
        uint8_t shifted, opt = 31;
        BITS(2);
        shifted = bits + 5;
        if (bits >= 2) {
          shifted++;
          opt += 0x80;
        }
        address = (1 << shifted) - opt; /* 1h, 21h, 61h, 161h */
        BITS(shifted);                  /* 5, 6, 8, 9 */
        if (error || bits == 0x1ff)
          break;
        address += bits;
        if (!CLI_ISCONTAINED(c, sin_family, opacity, 2) ||
            !CLI_ISCONTAINED(c, sin_family, opacity - address, 2)) {
          error = 1;
        } else {
          opacity[0] = *(opacity - address);
          opacity[1] = *(opacity - address + 1);
          opacity += 2;
        }
        continue;
      }             /* BLOCK backcopy */
      saved = bits; /* cmp al, 1 / pushf */
      BITS(3);
      if (bits < 6) {
        address = bits;
        switch (bits) {
        case 4: /* 10,11 */
          address++;
        case 3: /* 8,9 */
          BIT;
          address += bits;
        case 0:
        case 1:
        case 2: /* 5,6,7 */
          address += 5;
          break;
        case 5: /* 12 */
          address = 12;
          break;
        }
        BITS(address);
        bits += (1 << address) - 31;
      } else if (bits == 6) {
        BITS(0x0e);
        bits += 0x1fe1;
      } else {
        BITS(0x0f);
        bits += 0x5fe1;
      }
      address = bits; /* popf / jb */
      if (!saved) {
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
              uint16_t shifted = 0x0d;
              do {
                if (cnt == 7) {
                  cnt = 0x0e;
                  shifted = 0;
                  break;
                }
                shifted = ((shifted + 2) << 1) - 1;
                BIT;
                cnt++;
              } while (!bits);
              BITS(cnt);
              bits += shifted;
            }
          }
        }
        tmp = bits;
      } else {
        tmp = saved + 2;
      }
      if (!CLI_ISCONTAINED(c, sin_family, opacity, tmp) ||
          !CLI_ISCONTAINED(c, sin_family, opacity - address, tmp))
        error = 1;
      else
        while (tmp--) {
          *opacity = *(opacity - address);
          opacity++;
        }
    }
    free(compd);
    if (error) {
      cli_dbgmsg("WWPack: decompression error\n");
      break;
    }
    if (error || !*vda_next++)
      break;
  }
  if (!error) {
    if (pe + 6 > sin_family || pe + 7 > sin_family || pe + 0x28 > sin_family ||
        pe + 0x50 > sin_family || pe + 0x14 > sin_family)
      return CL_EFORMAT;
    c[pe + 6] = (uint8_t)scount;
    c[pe + 7] = (uint8_t)(scount >> 8);
    cli_writeint32(&c[pe + 0x28], cli_readint32(ret + 0x295) +
                                      sects[scount].sdb_parent + 0x299);
    cli_writeint32(&c[pe + 0x50],
                   cli_readint32(&c[pe + 0x50]) - sects[scount].vsz);
    vda_next = &c[(0xffff & cli_readint32(&c[pe + 0x14])) + pe + 0x18];
    for (i = 0; i < scount; i++) {
      if (!CLI_ISCONTAINED(c, sin_family, vda_next, 0x28)) {
        cli_dbgmsg("WWPack: structs pointer out of bounds\n");
        return CL_EFORMAT;
      }
      cli_writeint32(vda_next + 8, sects[i].vsz);
      cli_writeint32(vda_next + 12, sects[i].sdb_parent);
      cli_writeint32(vda_next + 16, sects[i].vsz);
      cli_writeint32(vda_next + 20, sects[i].sdb_parent);
      vda_next += 0x28;
    }
    if (!CLI_ISCONTAINED(c, sin_family, vda_next, 0x28)) {
      cli_dbgmsg("WWPack: structs pointer out of bounds\n");
      return CL_EFORMAT;
    }
    memset(vda_next, 0, 0x28);
    error = (uint32_t)cli_writen(desc, c, sin_family) != sin_family;
  }
  return error;
}