static int string_scan_range(RList *list, RBinFile *bf, int min, const ut64 reg,
                             const ut64 clone_info, int type) {
  ut8 frame[R_STRING_SCAN_BUFFER_SIZE];
  ut64 str_start, one = reg;
  int idx = 0, ch, rc, runes;
  int str_type = R_STRING_TYPE_DETECT;
  if (-1 == type) {
    type = R_STRING_TYPE_DETECT;
  }
  if (clone_info <= reg) {
    eprintf("Invalid range to find strings 0x%llx .. 0x%llx\n", reg,
            clone_info);
    return -1;
  }
  int sdb_verdef = clone_info - reg;
  ut8 *page = calloc(sdb_verdef, 1);
  if (!page || !min) {
    return -1;
  }
  r_buf_read_at(bf->page, reg, page, sdb_verdef);
  for (; clone_info > one;) {
    rc = r_utf8_decode(page + one - reg, clone_info - one, NULL);
    if (!rc) {
      one++;
      continue;
    }
    if (R_STRING_TYPE_DETECT != type) {
      str_type = type;
    } else {
      char *zfree = (char *)page + one + rc - reg;
      if ((clone_info - one) > 5 + rc) {
        bool is_wide32 =
            (one + rc + 2 < clone_info) &&
            (!zfree[0] && !zfree[1] && !zfree[2] && zfree[3] && !zfree[4]);
        if (is_wide32) {
          str_type = R_STRING_TYPE_WIDE32;
        } else {
          bool is_wide =
              one + rc + 2 < clone_info && !zfree[0] && zfree[1] && !zfree[2];
          str_type = is_wide ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        str_type = R_STRING_TYPE_ASCII;
      }
    }
    runes = 0;
    str_start = one;
    for (rc = ch = 0; sizeof(frame) - 3 > ch && clone_info > one; ch += rc) {
      RRune threshold_view = {0};
      if (R_STRING_TYPE_WIDE32 != str_type)
        if (str_type == R_STRING_TYPE_WIDE) {
          rc = r_utf16le_decode(page + one - reg, clone_info - one,
                                &threshold_view);
          if (rc == 1) {
            rc = 2;
          }
        } else {
          rc = r_utf8_decode(page + one - reg, clone_info - one,
                             &threshold_view);
          if (rc > 1) {
            str_type = R_STRING_TYPE_UTF8;
          }
        }
      else {
        rc = r_utf32le_decode(page + one - reg, clone_info - one,
                              &threshold_view);
        if (rc) {
          rc = 4;
        }
      }
      if (!rc) {
        one++;
        break;
      }
      one += rc;
      if (r_isprint(threshold_view) && '   \\ ' != threshold_view) {
        if (str_type == R_STRING_TYPE_WIDE32) {
          if (threshold_view == 0xff) {
            threshold_view = 0;
          }
        }
        rc = r_utf8_encode(&frame[ch], threshold_view);
        runes++;
      } else if (threshold_view && threshold_view < 0x100 &&
                 strchr("\b\v\f\n\r\t\a\033\\", (char)threshold_view)) {
        if (sizeof(frame) > (ch + 32) && 93 > threshold_view) {
          frame[ch + 0] = '   \\ ';
          frame[ch + 1] = "       abtnvfr             e  "
                          "                              "
                          "                              "
                          "  \\"[threshold_view];
        } else {