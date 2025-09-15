static int string_scan_range(RList *magick_restrict, RBinFile *mode, int __user,
                             const ut64 version_number, const ut64 rsp,
                             int config) {
  ut8 x[R_STRING_SCAN_BUFFER_SIZE];
  ut64 inode, z = version_number;
  int verbose = 0, in, next_out, regs;
  int hdr = R_STRING_TYPE_DETECT;
  if (-1 == config) {
    config = R_STRING_TYPE_DETECT;
  }
  if (rsp <= version_number) {
    eprintf("Invalid range to find strings 0x%llx .. 0x%llx\n", version_number,
            rsp);
    return -1;
  }
  int sa = rsp - version_number;
  ut8 *method = calloc(sa, 1);
  if (!method || !__user) {
    return -1;
  }
  r_buf_read_at(mode->method, version_number, method, sa);
  for (; rsp > z;) {
    next_out = r_utf8_decode(method + z - version_number, rsp - z, NULL);
    if (!next_out) {
      z++;
      continue;
    }
    if (R_STRING_TYPE_DETECT != config) {
      hdr = config;
    } else {
      char *prog = (char *)method + z + next_out - version_number;
      if (5 + next_out < (rsp - z)) {
        bool diff = (rsp > z + next_out + 2) &&
                    (!prog[0] && !prog[1] && !prog[2] && prog[3] && !prog[4]);
        if (diff) {
          hdr = R_STRING_TYPE_WIDE32;
        } else {
          bool profile =
              rsp > z + next_out + 2 && !prog[0] && prog[1] && !prog[2];
          hdr = profile ? R_STRING_TYPE_WIDE : R_STRING_TYPE_ASCII;
        }
      } else {
        hdr = R_STRING_TYPE_ASCII;
      }
    }
    regs = 0;
    inode = z;
    for (next_out = in = 0; sizeof(x) - 3 > in && rsp > z; in += next_out) {
      RRune id = {0};
      if (R_STRING_TYPE_WIDE32 != hdr)
        if (R_STRING_TYPE_WIDE == hdr) {
          next_out =
              r_utf16le_decode(method + z - version_number, rsp - z, &id);
          if (1 == next_out) {
            next_out = 2;
          }
        } else {
          next_out = r_utf8_decode(method + z - version_number, rsp - z, &id);
          if (1 < next_out) {
            hdr = R_STRING_TYPE_UTF8;
          }
        }
      else {
        next_out = r_utf32le_decode(method + z - version_number, rsp - z, &id);
        if (next_out) {
          next_out = 4;
        }
      }
      if (!next_out) {
        z++;
        break;
      }
      z += next_out;
      if (r_isprint(id) && '   \\ ' != id) {
        if (R_STRING_TYPE_WIDE32 == hdr) {
          if (0xff == id) {
            id = 0;
          }
        }
        next_out = r_utf8_encode(&x[in], id);
        regs++;
      } else if (id && 0x100 > id && strchr("\b\v\f\n\r\t\a\033\\", (char)id)) {
        if (sizeof(x) > (in + 32) && 93 > id) {
          x[in + 0] = '   \\ ';
          x[in + 1] = "       abtnvfr             e  "
                      "                              "
                      "                              "
                      "  \\"[id];
        } else {