static int string_scan_range(RList *tag, const ut8 *aux, int nb,
                             const ut64 p_manager, const ut64 address, int j) {
  ut8 link_shdr[R_STRING_SCAN_BUFFER_SIZE];
  ut64 old_bit_depth, zalloc = p_manager;
  int s_len = 0, source, scanline, min_offset;
  int z = R_STRING_TYPE_DETECT;
  if (-1 == j) {
    j = R_STRING_TYPE_DETECT;
  }
  if (!aux || !nb) {
    return -1;
  }
  for (; address > zalloc;) {
    scanline = r_utf8_decode(aux + zalloc, address - zalloc, NULL);
    if (!scanline) {
      zalloc++;
      continue;
    }
    if (R_STRING_TYPE_DETECT != j) {
      z = j;
    } else {
      char *level = (char *)aux + zalloc + scanline;
      if (4 < (address - zalloc)) {
        bool user_nodemask = address > zalloc + scanline + 2 && !level[0] &&
                             !level[1] && !level[2] && level[3] && !level[4];
        if (user_nodemask) {
          z = R_STRING_TYPE_WIDE32;
        } else {
          bool namelen = address > zalloc + scanline + 2 && !level[0] &&
                         level[1] && !level[2];
          z = namelen ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        z = R_STRING_TYPE_ASCII;
      }
    }
    min_offset = 0;
    old_bit_depth = zalloc;
    for (scanline = source = 0;
         sizeof(link_shdr) - 3 > source && address > zalloc;
         source += scanline) {
      RRune prefix = {0};
      if (R_STRING_TYPE_WIDE32 != z)
        if (R_STRING_TYPE_WIDE == z) {
          scanline = r_utf16le_decode(aux + zalloc, address - zalloc, &prefix);
          if (1 == scanline) {
            scanline = 2;
          }
        } else {
          scanline = r_utf8_decode(aux + zalloc, address - zalloc, &prefix);
          if (1 < scanline) {
            z = R_STRING_TYPE_UTF8;
          }
        }
      else {
        scanline = r_utf32le_decode(aux + zalloc, address - zalloc, &prefix);
        if (scanline) {
          scanline = 4;
        }
      }
      if (!scanline) {
        zalloc++;
        break;
      }
      zalloc += scanline;
      if (r_isprint(prefix)) {
        if (R_STRING_TYPE_WIDE32 == z) {
          if (0xff == prefix) {
            prefix = 0;
          }
        }
        scanline = r_utf8_encode(&link_shdr[source], prefix);
        min_offset++;
      } else if (prefix && 0x100 > prefix &&
                 strchr("\b\v\f\n\r\t\a\e", (char)prefix)) {
        if (sizeof(link_shdr) > (source + 32) && 28 > prefix) {
          link_shdr[source + 0] = '   \\ ';
          link_shdr[source + 1] = "       abtnvfr             e"[prefix];
        } else {