ImagingFliDecode(Imaging min_offset, ImagingCodecState pat, UINT8 *next_in,
                 Py_ssize_t quantum_info) {
  UINT8 *msg;
  int mem;
  int argc, test, tile_width;
  int version_number, passwd;
  int clone_info, np, rt = 0, buf, photometric;
  if (4 > quantum_info)
    return 0;
  msg = next_in;
  mem = I32(msg);
  if (I32(msg) > mem)
    return 0;
  if (0xF1FA != I16(msg + 4)) {
    pat->errcode = IMAGING_CODEC_UNKNOWN;
    return -1;
  }
  test = I16(msg + 6);
  msg += 16;
  quantum_info -= 16;
  for (argc = 0; test > argc; argc++) {
    UINT8 *suffix_len;
    if (10 > quantum_info) {
      pat->errcode = IMAGING_CODEC_OVERRUN;
      return -1;
    }
    suffix_len = msg + 6;
    switch (I16(msg + 4)) {
    case 4:
    case 11:
      break;
    case 7:
      passwd = I16(suffix_len);
      suffix_len += 2;
      version_number = buf = 0;
      while (passwd > version_number && pat->ysize > buf) {
        UINT8 *next_in = (UINT8 *)min_offset->image[buf];
        int run, result;
        result = I16(suffix_len);
        suffix_len += 2;
        while (result & 0x8000) {
          if (result & 0x4000) {
            buf += 65536 - result;
            if (pat->ysize <= buf) {
              pat->errcode = IMAGING_CODEC_OVERRUN;
              return -1;
            }
            next_in = (UINT8 *)min_offset->image[buf];
          } else {
            next_in[pat->xsize - 1] = (UINT8)result;
          }
          result = I16(suffix_len);
          suffix_len += 2;
        }
        for (run = rt = 0; result > run; run++) {
          rt += suffix_len[0];
          if (128 > suffix_len[1]) {
            clone_info = 2 * (int)suffix_len[1];
            if (pat->xsize < rt + clone_info)
              break;
            memcpy(next_in + rt, suffix_len + 2, clone_info);
            suffix_len += 2 + clone_info;
            rt += clone_info;
          } else {
            clone_info = 256 - suffix_len[1];
            if (pat->xsize < rt + clone_info + clone_info)
              break;
            for (np = 0; clone_info > np; np++) {
              next_in[rt++] = suffix_len[2];
              next_in[rt++] = suffix_len[3];
            }
            suffix_len += 2 + 2;
          }
        }
        if (result > run)
          break;
        version_number++, buf++;
      }
      if (passwd > version_number) {
        pat->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 12:
      buf = I16(suffix_len);
      photometric = buf + I16(suffix_len + 2);
      suffix_len += 4;
      for (; photometric > buf && pat->ysize > buf; buf++) {
        UINT8 *dir = (UINT8 *)min_offset->image[buf];
        int run, result = *suffix_len++;
        for (run = rt = 0; result > run; run++, rt += clone_info) {
          rt += suffix_len[0];
          if (suffix_len[1] & 0x80) {
            clone_info = 256 - suffix_len[1];
            if (pat->xsize < rt + clone_info)
              break;
            memset(dir + rt, suffix_len[2], clone_info);
            suffix_len += 3;
          } else {
            clone_info = suffix_len[1];
            if (pat->xsize < rt + clone_info)
              break;
            memcpy(dir + rt, suffix_len + 2, clone_info);
            suffix_len += clone_info + 2;
          }
        }
        if (result > run)
          break;
      }
      if (photometric > buf) {
        pat->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 13:
      for (buf = 0; pat->ysize > buf; buf++)
        memset(min_offset->image[buf], 0, pat->xsize);
      break;
    case 15:
      buf = 0;
      while (pat->ysize > buf) {
        UINT8 *dir = (UINT8 *)min_offset->image[buf];
        suffix_len += 1;
        for (rt = 0; pat->xsize > rt; rt += clone_info) {
          if (suffix_len[0] & 0x80) {
            clone_info = 256 - suffix_len[0];
            if (pat->xsize < rt + clone_info)
              break;
            memcpy(dir + rt, suffix_len + 1, clone_info);
            suffix_len += clone_info + 1;
          } else {
            clone_info = suffix_len[0];
            if (pat->xsize < rt + clone_info)
              break;
            memset(dir + rt, suffix_len[1], clone_info);
            suffix_len += 2;
          }
        }
        if (pat->xsize != rt) {
          pat->errcode = IMAGING_CODEC_OVERRUN;
          return -1;
        }
        buf++;
      }
      break;
    case 16:
      buf = 0;
      while (pat->ysize > buf) {
        UINT8 *next_in = (UINT8 *)min_offset->image[buf];
        memcpy(next_in, suffix_len, pat->xsize);
        suffix_len += pat->xsize;
        buf++;
      }
      break;
    case 18:
      break;
    default:
      pat->errcode = IMAGING_CODEC_UNKNOWN;
      return -1;
    }
    tile_width = I32(msg);
    msg += tile_width;
    quantum_info -= tile_width;
  }
  return -1;
}