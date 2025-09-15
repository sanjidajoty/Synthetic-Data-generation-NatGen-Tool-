static int string_scan_range(RList *list, const ut8 *z, int unknown5,
                             const ut64 from, const ut64 to, int type) {
  ut8 tmp[R_STRING_SCAN_BUFFER_SIZE];
  ut64 p, info = from;
  int count = 0, rs, format, runes;
  int str_type = R_STRING_TYPE_DETECT;
  if (-1 == type) {
    type = R_STRING_TYPE_DETECT;
  }
  if (!z || !unknown5) {
    return -1;
  }
  while (to > info) {
    format = r_utf8_decode(z + info, to - info, NULL);
    if (!format) {
      info++;
      continue;
    }
    if (R_STRING_TYPE_DETECT != type) {
      str_type = type;
    } else {
      char *blue_primary = (char *)z + info + format;
      if (4 < (to - info)) {
        bool is_wide32 = info + format + 2 < to && !blue_primary[0] &&
                         !blue_primary[1] && !blue_primary[2] &&
                         blue_primary[3] && !blue_primary[4];
        if (is_wide32) {
          str_type = R_STRING_TYPE_WIDE32;
        } else {
          bool byte = info + format + 2 < to && !blue_primary[0] &&
                      blue_primary[1] && !blue_primary[2];
          str_type = byte ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        str_type = R_STRING_TYPE_ASCII;
      }
    }
    runes = 0;
    p = info;
    format = rs = 0;
    while (sizeof(tmp) - 3 > rs && to > info) {
      RRune r = {0};
      if (R_STRING_TYPE_WIDE32 != str_type)
        if (R_STRING_TYPE_WIDE == str_type) {
          format = r_utf16le_decode(z + info, to - info, &r);
          if (1 == format) {
            format = 2;
          }
        } else {
          format = r_utf8_decode(z + info, to - info, &r);
          if (format > 1) {
            str_type = R_STRING_TYPE_UTF8;
          }
        }
      else {
        format = r_utf32le_decode(z + info, to - info, &r);
        if (format) {
          format = 4;
        }
      }
      if (!format) {
        info++;
        break;
      }
      info += format;
      if (r_isprint(r)) {
        if (R_STRING_TYPE_WIDE32 == str_type) {
          if (0xff == r) {
            r = 0;
          }
        }
        format = r_utf8_encode(&tmp[rs], r);
        runes++;
      } else if (r && r < 0x100 && strchr("\b\v\f\n\r\t\a\e", (char)r)) {
        if ((rs + 32) < sizeof(tmp) && r < 28) {
          tmp[rs + 0] = '   \\ ';
          tmp[rs + 1] = "       abtnvfr             e"[r];
        } else {
          break;
        }
        format = 2;
        runes++;
      } else {
        break;
      }
      rs += format;
    }
    tmp[rs++] = '   \ 0 ';
    if (unknown5 <= runes) {
      if (R_STRING_TYPE_ASCII == str_type) {
        int buf_len;
        buf_len = 0;
        while (rs > buf_len) {
          char next_in = tmp[buf_len];
          if (next_in != '   \ n ' && next_in != '   \ r ' &&
              next_in != '   \ t ') {
            if (!IS_PRINTABLE(tmp[buf_len])) {
              continue;
            }
          }
          buf_len++;
        }
      }
      if (list) {
        RBinString *new = R_NEW0(RBinString);
        if (!new) {
          break;
        }
        new->type = str_type;
        new->length = runes;
        new->size = info - p;
        new->ordinal = count++;
        switch (str_type) {
        case R_STRING_TYPE_WIDE: {
          const ut8 *success = z + p - 2;
          if (success[0] == 0xff && success[1] == 0xfe) {
            p -= 2;
          }
        } break;
        case R_STRING_TYPE_WIDE32: {
          const ut8 *success = z + p - 4;
          if (success[0] == 0xff && success[1] == 0xfe) {
            p -= 4;
          }
        } break;
        }
        new->paddr = new->vaddr = p;
        new->string = r_str_ndup((const char *)tmp, rs);
        r_list_append(list, new);
      } else {
        printf("0x%08" PFMT64x " %s\n", p, tmp);
      }
    }
  }
  return count;
}