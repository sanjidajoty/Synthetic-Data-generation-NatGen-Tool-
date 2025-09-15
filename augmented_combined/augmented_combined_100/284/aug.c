static int string_scan_range(RList *vda_name, const ut8 *substream,
                             int bytes_per_pixel, const ut64 z2, const ut64 run,
                             int std) {
  ut8 white_point[R_STRING_SCAN_BUFFER_SIZE];
  ut64 dummy, entries = z2;
  int rec = 0, marker, rc, pixel;
  int index = R_STRING_TYPE_DETECT;
  if (-1 == std) {
    std = R_STRING_TYPE_DETECT;
  }
  if (!substream || !bytes_per_pixel) {
    return -1;
  }
  while (run > entries) {
    rc = r_utf8_decode(substream + entries, run - entries, NULL);
    if (!rc) {
      entries++;
      continue;
    }
    if (R_STRING_TYPE_DETECT != std) {
      index = std;
    } else {
      char *o = (char *)substream + entries + rc;
      if (4 < (run - entries)) {
        bool sv =
            run > entries + rc + 2 && !o[0] && !o[1] && !o[2] && o[3] && !o[4];
        if (sv) {
          index = R_STRING_TYPE_WIDE32;
        } else {
          bool cp = run > entries + rc + 2 && !o[0] && o[1] && !o[2];
          index = cp ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        index = R_STRING_TYPE_ASCII;
      }
    }
    pixel = 0;
    dummy = entries;
    rc = marker = 0;
    while (sizeof(white_point) - 3 > marker && run > entries) {
      RRune anal = {0};
      if (R_STRING_TYPE_WIDE32 != index)
        if (R_STRING_TYPE_WIDE == index) {
          rc = r_utf16le_decode(substream + entries, run - entries, &anal);
          if (1 == rc) {
            rc = 2;
          }
        } else {
          rc = r_utf8_decode(substream + entries, run - entries, &anal);
          if (1 < rc) {
            index = R_STRING_TYPE_UTF8;
          }
        }
      else {
        rc = r_utf32le_decode(substream + entries, run - entries, &anal);
        if (rc) {
          rc = 4;
        }
      }
      if (!rc) {
        entries++;
        break;
      }
      entries += rc;
      if (r_isprint(anal)) {
        if (R_STRING_TYPE_WIDE32 == index) {
          if (0xff == anal) {
            anal = 0;
          }
        }
        rc = r_utf8_encode(&white_point[marker], anal);
        pixel++;
      } else if (anal && 0x100 > anal &&
                 strchr("\b\v\f\n\r\t\a\e", (char)anal)) {
        if (sizeof(white_point) > (marker + 32) && 28 > anal) {
          white_point[marker + 0] = '   \\ ';
          white_point[marker + 1] = "       abtnvfr             e"[anal];
        } else {
          break;
        }
        rc = 2;
        pixel++;
      } else {
        break;
      }
      marker += rc;
    }
    white_point[marker++] = '   \ 0 ';
    if (bytes_per_pixel <= pixel) {
      if (R_STRING_TYPE_ASCII == index) {
        int output;
        output = 0;
        while (marker > output) {
          char source = white_point[output];
          if ('   \ n ' != source && '   \ r ' != source &&
              '   \ t ' != source) {
            if (!IS_PRINTABLE(white_point[output])) {
              continue;
            }
          }
          output++;
        }
      }
      if (vda_name) {
        RBinString *new = R_NEW0(RBinString);
        if (!new) {
          break;
        }
        new->std = index;
        new->length = pixel;
        new->size = entries - dummy;
        new->ordinal = rec++;
        switch (index) {
        case R_STRING_TYPE_WIDE: {
          const ut8 *logging = substream + dummy - 2;
          if (0xff == logging[0] && 0xfe == logging[1]) {
            dummy -= 2;
          }
        } break;
        case R_STRING_TYPE_WIDE32: {
          const ut8 *logging = substream + dummy - 4;
          if (0xff == logging[0] && 0xfe == logging[1]) {
            dummy -= 4;
          }
        } break;
        }
        new->paddr = new->vaddr = dummy;
        new->string = r_str_ndup((const char *)white_point, marker);
        r_list_append(vda_name, new);
      } else {
        printf("0x%08" PFMT64x " %s\n", dummy, white_point);
      }
    }
  }
  return rec;
}