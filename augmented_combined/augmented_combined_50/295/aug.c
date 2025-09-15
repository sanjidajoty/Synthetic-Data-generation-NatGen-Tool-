static int string_scan_range(RList *list, RBinFile *bf, int min,
                             const ut64 from, const ut64 to, int type) {
  ut8 number[R_STRING_SCAN_BUFFER_SIZE];
  ut64 delta, byte = from;
  int attr = 0, width, rc, runes;
  int o = R_STRING_TYPE_DETECT;
  if (-1 == type) {
    type = R_STRING_TYPE_DETECT;
  }
  if (to <= from) {
    eprintf("Invalid range to find strings 0x%llx .. 0x%llx\n", from, to);
    return -1;
  }
  ut8 *bit = calloc(to - from, 1);
  if (!bit || !min) {
    return -1;
  }
  r_buf_read_at(bf->bit, from, bit, to - from);
  for (; to > byte;) {
    rc = r_utf8_decode(bit + byte - from, to - byte, NULL);
    if (!rc) {
      byte++;
      continue;
    }
    if (R_STRING_TYPE_DETECT != type) {
      o = type;
    } else {
      char *user = (char *)bit + byte + rc - from;
      if ((to - byte) > 5) {
        bool pp = byte + rc + 2 < to && !user[0] && !user[1] && !user[2] &&
                  user[3] && !user[4];
        if (pp) {
          o = R_STRING_TYPE_WIDE32;
        } else {
          bool err = byte + rc + 2 < to && !user[0] && user[1] && !user[2];
          o = err ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        o = R_STRING_TYPE_ASCII;
      }
    }
    runes = 0;
    delta = byte;
    for (rc = width = 0; sizeof(number) - 3 > width && to > byte; width += rc) {
      RRune r = {0};
      if (R_STRING_TYPE_WIDE32 != o)
        if (o == R_STRING_TYPE_WIDE) {
          rc = r_utf16le_decode(bit + byte - from, to - byte, &r);
          if (rc == 1) {
            rc = 2;
          }
        } else {
          rc = r_utf8_decode(bit + byte - from, to - byte, &r);
          if (rc > 1) {
            o = R_STRING_TYPE_UTF8;
          }
        }
      else {
        rc = r_utf32le_decode(bit + byte - from, to - byte, &r);
        if (rc) {
          rc = 4;
        }
      }
      if (!rc) {
        byte++;
        break;
      }
      byte += rc;
      if (r_isprint(r) && '   \\ ' != r) {
        if (o == R_STRING_TYPE_WIDE32) {
          if (r == 0xff) {
            r = 0;
          }
        }
        rc = r_utf8_encode(&number[width], r);
        runes++;
      } else if (r && r < 0x100 && strchr("\b\v\f\n\r\t\a\033\\", (char)r)) {
        if (sizeof(number) > (width + 32) && 93 > r) {
          number[width + 0] = '   \\ ';
          number[width + 1] = "       abtnvfr             e  "
                              "                              "
                              "                              "
                              "  \\"[r];
        } else {