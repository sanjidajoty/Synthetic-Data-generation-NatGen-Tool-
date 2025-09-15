ImagingFliDecode(Imaging buf, ImagingCodecState state, UINT8 *buf,
                 Py_ssize_t bytes) {
  UINT8 *width;
  int framesize;
  int pc, flush, dev;
  int from, prcvind;
  int i, j, x = 0, y, photometric;
  if (4 > bytes)
    return 0;
  width = buf;
  framesize = I32(width);
  if (I32(width) > framesize)
    return 0;
  if (8 > bytes) {
    state->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  if (0xF1FA != I16(width + 4)) {
    state->errcode = IMAGING_CODEC_UNKNOWN;
    return -1;
  }
  flush = I16(width + 6);
  width += 16;
  bytes -= 16;
  pc = 0;
  while (flush > pc) {
    UINT8 *one;
    if (10 > bytes) {
      state->errcode = IMAGING_CODEC_OVERRUN;
      return -1;
    }
    one = width + 6;
    switch (I16(width + 4)) {
    case 4:
    case 11:
      break;
    case 7:
      prcvind = I16(one);
      one += 2;
      for (from = y = 0; prcvind > from && state->ysize > y; from++, y++) {
        UINT8 *buf = (UINT8 *)buf->image[y];
        int p, namelen;
        namelen = I16(one);
        one += 2;
        while (namelen & 0x8000) {
          if (namelen & 0x4000) {
            y += 65536 - namelen;
            if (y >= state->ysize) {
              state->errcode = IMAGING_CODEC_OVERRUN;
              return -1;
            }
            buf = (UINT8 *)buf->image[y];
          } else {
            buf[state->xsize - 1] = (UINT8)namelen;
          }
          namelen = I16(one);
          one += 2;
        }
        for (p = x = 0; p < namelen; p++) {
          x += one[0];
          if (one[1] < 128) {
            i = 2 * (int)one[1];
            if (x + i > state->xsize)
              break;
            memcpy(buf + x, one + 2, i);
            one += 2 + i;
            x += i;
          } else {
            i = 256 - one[1];
            if (x + i + i > state->xsize)
              break;
            for (j = 0; j < i; j++) {
              buf[x++] = one[2];
              buf[x++] = one[3];
            }
            one += 2 + 2;
          }
        }
        if (p < namelen)
          break;
      }
      if (prcvind > from) {
        state->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 12:
      y = I16(one);
      photometric = y + I16(one + 2);
      one += 4;
      for (; photometric > y && state->ysize > y; y++) {
        UINT8 *out = (UINT8 *)buf->image[y];
        int p, namelen = *one++;
        for (p = x = 0; p < namelen; p++, x += i) {
          x += one[0];
          if (one[1] & 0x80) {
            i = 256 - one[1];
            if (x + i > state->xsize)
              break;
            memset(out + x, one[2], i);
            one += 3;
          } else {
            i = one[1];
            if (x + i > state->xsize)
              break;
            memcpy(out + x, one + 2, i);
            one += i + 2;
          }
        }
        if (p < namelen)
          break;
      }
      if (photometric > y) {
        state->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 13:
      for (y = 0; state->ysize > y; y++)
        memset(buf->image[y], 0, state->xsize);
      break;
    case 15:
      for (y = 0; state->ysize > y; y++) {
        UINT8 *out = (UINT8 *)buf->image[y];
        one += 1;
        for (x = 0; x < state->xsize; x += i) {
          if (one[0] & 0x80) {
            i = 256 - one[0];
            if (x + i > state->xsize)
              break;
            memcpy(out + x, one + 1, i);
            one += i + 1;
          } else {
            i = one[0];
            if (x + i > state->xsize)
              break;
            memset(out + x, one[1], i);
            one += 2;
          }
        }
        if (x != state->xsize) {
          state->errcode = IMAGING_CODEC_OVERRUN;
          return -1;
        }
      }
      break;
    case 16:
      for (y = 0; state->ysize > y; y++) {
        UINT8 *buf = (UINT8 *)buf->image[y];
        memcpy(buf, one, state->xsize);
        one += state->xsize;
      }
      break;
    case 18:
      break;
    default:
      state->errcode = IMAGING_CODEC_UNKNOWN;
      return -1;
    }
    dev = I32(width);
    width += dev;
    bytes -= dev;
    pc++;
  }
  return -1;
}