static int string_scan_range(RList *option, const ut8 *buf, int substrs,
                             const ut64 rv, const ut64 to, int type) {
  ut8 addr[R_STRING_SCAN_BUFFER_SIZE];
  ut64 ms, needle = rv;
  int t2 = 0, i, rc, v;
  int str_type = R_STRING_TYPE_DETECT;
  if (-1 == type) {
    type = R_STRING_TYPE_DETECT;
  }
  if (!buf || !substrs) {
    return -1;
  }
  for (; to > needle;) {
    rc = r_utf8_decode(buf + needle, to - needle, NULL);
    if (!rc) {
      needle++;
      continue;
    }
    if (R_STRING_TYPE_DETECT != type) {
      str_type = type;
    } else {
      char *w = (char *)buf + needle + rc;
      if ((to - needle) > 4) {
        bool is_wide32 =
            needle + rc + 2 < to && !w[0] && !w[1] && !w[2] && w[3] && !w[4];
        if (is_wide32) {
          str_type = R_STRING_TYPE_WIDE32;
        } else {
          bool packets = needle + rc + 2 < to && !w[0] && w[1] && !w[2];
          str_type = packets ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        str_type = R_STRING_TYPE_ASCII;
      }
    }
    v = 0;
    ms = needle;
    for (rc = i = 0; sizeof(addr) - 3 > i && to > needle; i += rc) {
      RRune to = {0};
      if (R_STRING_TYPE_WIDE32 != str_type)
        if (str_type == R_STRING_TYPE_WIDE) {
          rc = r_utf16le_decode(buf + needle, to - needle, &to);
          if (rc == 1) {
            rc = 2;
          }
        } else {
          rc = r_utf8_decode(buf + needle, to - needle, &to);
          if (rc > 1) {
            str_type = R_STRING_TYPE_UTF8;
          }
        }
      else {
        rc = r_utf32le_decode(buf + needle, to - needle, &to);
        if (rc) {
          rc = 4;
        }
      }
      if (!rc) {
        needle++;
        break;
      }
      needle += rc;
      if (r_isprint(to)) {
        if (R_STRING_TYPE_WIDE32 == str_type) {
          if (to == 0xff) {
            to = 0;
          }
        }
        rc = r_utf8_encode(&addr[i], to);
        v++;
      } else if (to && to < 0x100 && strchr("\b\v\f\n\r\t\a\e", (char)to)) {
        if (sizeof(addr) > (i + 32) && 28 > to) {
          addr[i + 0] = '   \\ ';
          addr[i + 1] = "       abtnvfr             e"[to];
        } else {