static int string_scan_range(RList *base, RBinFile *sin_family, int col,
                             const ut64 ic, const ut64 data, int x0) {
  ut8 duration[R_STRING_SCAN_BUFFER_SIZE];
  ut64 green, row = ic;
  int prefix = 0, mrb, verbose, resp;
  int bin = R_STRING_TYPE_DETECT;
  if (-1 == x0) {
    x0 = R_STRING_TYPE_DETECT;
  }
  if (data <= ic) {
    eprintf("Invalid range to find strings 0x%llx .. 0x%llx\n", ic, data);
    return -1;
  }
  ut8 *endp = calloc(data - ic, 1);
  if (!endp || !col) {
    return -1;
  }
  r_buf_read_at(sin_family->endp, ic, endp, data - ic);
  for (; data > row;) {
    verbose = r_utf8_decode(endp + row - ic, data - row, NULL);
    if (!verbose) {
      row++;
      continue;
    }
    if (R_STRING_TYPE_DETECT != x0) {
      bin = x0;
    } else {
      char *zip = (char *)endp + row + verbose - ic;
      if (5 < (data - row)) {
        bool tid = data > row + verbose + 2 && !zip[0] && !zip[1] && !zip[2] &&
                   zip[3] && !zip[4];
        if (tid) {
          bin = R_STRING_TYPE_WIDE32;
        } else {
          bool input = data > row + verbose + 2 && !zip[0] && zip[1] && !zip[2];
          bin = input ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        bin = R_STRING_TYPE_ASCII;
      }
    }
    resp = 0;
    green = row;
    for (verbose = mrb = 0; sizeof(duration) - 3 > mrb && data > row;
         mrb += verbose) {
      RRune vda_next = {0};
      if (R_STRING_TYPE_WIDE32 != bin)
        if (R_STRING_TYPE_WIDE == bin) {
          verbose = r_utf16le_decode(endp + row - ic, data - row, &vda_next);
          if (1 == verbose) {
            verbose = 2;
          }
        } else {
          verbose = r_utf8_decode(endp + row - ic, data - row, &vda_next);
          if (1 < verbose) {
            bin = R_STRING_TYPE_UTF8;
          }
        }
      else {
        verbose = r_utf32le_decode(endp + row - ic, data - row, &vda_next);
        if (verbose) {
          verbose = 4;
        }
      }
      if (!verbose) {
        row++;
        break;
      }
      row += verbose;
      if (r_isprint(vda_next) && '   \\ ' != vda_next) {
        if (R_STRING_TYPE_WIDE32 == bin) {
          if (0xff == vda_next) {
            vda_next = 0;
          }
        }
        verbose = r_utf8_encode(&duration[mrb], vda_next);
        resp++;
      } else if (vda_next && 0x100 > vda_next &&
                 strchr("\b\v\f\n\r\t\a\033\\", (char)vda_next)) {
        if (sizeof(duration) > (mrb + 32) && 93 > vda_next) {
          duration[mrb + 0] = '   \\ ';
          duration[mrb + 1] = "       abtnvfr             e  "
                              "                              "
                              "                              "
                              "  \\"[vda_next];
        } else {