int wwunpack(uint8_t *ic, uint32_t proceed, uint8_t *dst,
             struct cli_exe_section *samples_per_pixel, uint16_t str_type,
             uint32_t packet, int source) {
  uint8_t *length = dst + 0x2a1, *metadata, *rpy, *white_point, *channels, iter;
  uint32_t prchind, w, link_shdr, u, y;
  int af = 0, property;
  cli_dbgmsg("in wwunpack\n");
  while (1) {
    if (!CLI_ISCONTAINED(dst, samples_per_pixel[str_type].rsz, length, 17)) {
      cli_dbgmsg("WWPack: Array of structs out of section\n");
      break;
    }
    prchind = samples_per_pixel[str_type].psd_info -
              cli_readint32(length); /* src delta / dst delta - not used /
                                        dwords / end of src */
    length += 8;
    link_shdr = cli_readint32(length) * 4;
    length += 4;
    w = cli_readint32(length);
    length += 4;
    white_point = channels = ic + prchind + w + 4 - link_shdr;
    if (!link_shdr || !CLI_ISCONTAINED(ic, proceed, white_point, link_shdr)) {
      cli_dbgmsg("WWPack: Compressed data out of file\n");
      break;
    }
    cli_dbgmsg("WWP: src: %x, szd: %x, srcend: %x - %x\n", prchind, link_shdr,
               w, w + 4 - link_shdr);
    if (!(metadata = cli_malloc(link_shdr))) {
      cli_dbgmsg("WWPack: Unable to allocate memory for compd\n");
      break;
    }
    memcpy(metadata, white_point, link_shdr);
    memset(white_point, -1, link_shdr); /*FIXME*/
    rpy = metadata;
    RESEED;
    while (!af) {
      uint32_t sections, protocol;
      uint8_t tmp;
      BIT;
      if (!y) { /* BYTE copy */
        if (rpy - metadata >= link_shdr ||
            !CLI_ISCONTAINED(ic, proceed, channels, 1))
          af = 1;
        else
          *channels++ = *rpy++;
        continue;
      }
      BITS(2);
      if (y == 3) { /* WORD backcopy */
        uint8_t alpha, client = 31;
        BITS(2);
        alpha = y + 5;
        if (y >= 2) {
          alpha++;
          client += 0x80;
        }
        sections = (1 << alpha) - client; /* 1h, 21h, 61h, 161h */
        BITS(alpha);                      /* 5, 6, 8, 9 */
        if (af || y == 0x1ff)
          break;
        sections += y;
        if (!CLI_ISCONTAINED(ic, proceed, channels, 2) ||
            !CLI_ISCONTAINED(ic, proceed, channels - sections, 2)) {
          af = 1;
        } else {
          channels[0] = *(channels - sections);
          channels[1] = *(channels - sections + 1);
          channels += 2;
        }
        continue;
      }        /* BLOCK backcopy */
      tmp = y; /* cmp al, 1 / pushf */
      BITS(3);
      if (y < 6) {
        sections = y;
        switch (y) {
        case 4: /* 10,11 */
          sections++;
        case 3: /* 8,9 */
          BIT;
          sections += y;
        case 0:
        case 1:
        case 2: /* 5,6,7 */
          sections += 5;
          break;
        case 5: /* 12 */
          sections = 12;
          break;
        }
        BITS(sections);
        y += (1 << sections) - 31;
      } else if (y == 6) {
        BITS(0x0e);
        y += 0x1fe1;
      } else {
        BITS(0x0f);
        y += 0x5fe1;
      }
      sections = y; /* popf / jb */
      if (!tmp) {
        BIT;
        if (!y) {
          BIT;
          y += 5;
        } else {
          BITS(3);
          if (y) {
            y += 6;
          } else {
            BITS(4);
            if (y) {
              y += 13;
            } else {
              uint8_t prec = 4;
              uint16_t alpha = 0x0d;
              do {
                if (prec == 7) {
                  prec = 0x0e;
                  alpha = 0;
                  break;
                }
                alpha = ((alpha + 2) << 1) - 1;
                BIT;
                prec++;
              } while (!y);
              BITS(prec);
              y += alpha;
            }
          }
        }
        protocol = y;
      } else {
        protocol = tmp + 2;
      }
      if (!CLI_ISCONTAINED(ic, proceed, channels, protocol) ||
          !CLI_ISCONTAINED(ic, proceed, channels - sections, protocol))
        af = 1;
      else
        while (protocol--) {
          *channels = *(channels - sections);
          channels++;
        }
    }
    free(metadata);
    if (af) {
      cli_dbgmsg("WWPack: decompression error\n");
      break;
    }
    if (af || !*length++)
      break;
  }
  if (!af) {
    if (packet + 6 > proceed || packet + 7 > proceed ||
        packet + 0x28 > proceed || packet + 0x50 > proceed ||
        packet + 0x14 > proceed)
      return CL_EFORMAT;
    ic[packet + 6] = (uint8_t)str_type;
    ic[packet + 7] = (uint8_t)(str_type >> 8);
    cli_writeint32(&ic[packet + 0x28],
                   cli_readint32(dst + 0x295) +
                       samples_per_pixel[str_type].psd_info + 0x299);
    cli_writeint32(&ic[packet + 0x50], cli_readint32(&ic[packet + 0x50]) -
                                           samples_per_pixel[str_type].vsz);
    length = &ic[(0xffff & cli_readint32(&ic[packet + 0x14])) + packet + 0x18];
    for (property = 0; property < str_type; property++) {
      if (!CLI_ISCONTAINED(ic, proceed, length, 0x28)) {
        cli_dbgmsg("WWPack: structs pointer out of bounds\n");
        return CL_EFORMAT;
      }
      cli_writeint32(length + 8, samples_per_pixel[property].vsz);
      cli_writeint32(length + 12, samples_per_pixel[property].psd_info);
      cli_writeint32(length + 16, samples_per_pixel[property].vsz);
      cli_writeint32(length + 20, samples_per_pixel[property].psd_info);
      length += 0x28;
    }
    if (!CLI_ISCONTAINED(ic, proceed, length, 0x28)) {
      cli_dbgmsg("WWPack: structs pointer out of bounds\n");
      return CL_EFORMAT;
    }
    memset(length, 0, 0x28);
    af = (uint32_t)cli_writen(source, ic, proceed) != proceed;
  }
  return af;
}