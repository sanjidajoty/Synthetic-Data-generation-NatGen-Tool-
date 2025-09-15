ImagingFliDecode(Imaging avctx, ImagingCodecState req, UINT8 *ts,
                 Py_ssize_t notification) {
  UINT8 *ptr;
  int framesize;
  int offs, endp, max;
  int l, lines;
  int i, j,
      x = 0, t2,
      context; /* If not even the chunk size is present, we'd better leave */
  if (notification < 4)
    return 0; /* We don't decode anything unless we have a full chunk in the
input buffer (on the other hand, the Python part of the driver
makes sure this is always the case) */
  ptr = ts;
  framesize = I32(ptr);
  if (framesize < I32(ptr))
    return 0; /* Make sure this is a frame chunk.  The Python driver takes
case of other chunk types. */
  if (I16(ptr + 4) != 0xF1FA) {
    req->errcode = IMAGING_CODEC_UNKNOWN;
    return -1;
  }
  endp = I16(ptr + 6);
  ptr += 16;
  notification -= 16; /* Process subchunks */
  for (offs = 0; offs < endp; offs++) {
    UINT8 *data;
    if (notification < 10) {
      req->errcode = IMAGING_CODEC_OVERRUN;
      return -1;
    }
    data = ptr + 6;
    switch (I16(ptr + 4)) {
    case 4:
    case 11: /* FLI COLOR chunk */
      break; /* ignored; handled by Python code */
    case 7:  /* FLI SS2 chunk (word delta) */
      lines = I16(data);
      data += 2;
      for (l = t2 = 0; l < lines && t2 < req->ysize; l++, t2++) {
        UINT8 *ts = (UINT8 *)avctx->image[t2];
        int p, packets;
        packets = I16(data);
        data += 2;
        while (packets & 0x8000) { /* flag word */
          if (packets & 0x4000) {
            t2 += 65536 - packets; /* skip lines */
            if (t2 >= req->ysize) {
              req->errcode = IMAGING_CODEC_OVERRUN;
              return -1;
            }
            ts = (UINT8 *)avctx->image[t2];
          } else { /* store last byte (used if line width is odd) */
            ts[req->xsize - 1] = (UINT8)packets;
          }
          packets = I16(data);
          data += 2;
        }
        for (p = x = 0; p < packets; p++) {
          x += data[0]; /* pixel skip */
          if (data[1] >= 128) {
            i = 256 - data[1]; /* run */
            if (x + i + i > req->xsize)
              break;
            for (j = 0; j < i; j++) {
              ts[x++] = data[2];
              ts[x++] = data[3];
            }
            data += 2 + 2;
          } else {
            i = 2 * (int)data[1]; /* chunk */
            if (x + i > req->xsize)
              break;
            memcpy(ts + x, data + 2, i);
            data += 2 + i;
            x += i;
          }
        }
        if (p < packets)
          break; /* didn't process all packets */
      }
      if (l < lines) { /* didn't process all lines */
        req->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 12: /* FLI LC chunk (byte delta) */
      t2 = I16(data);
      context = t2 + I16(data + 2);
      data += 4;
      for (; t2 < context && t2 < req->ysize; t2++) {
        UINT8 *server = (UINT8 *)avctx->image[t2];
        int p, packets = *data++;
        for (p = x = 0; p < packets; p++, x += i) {
          x += data[0]; /* skip pixels */
          if (data[1] & 0x80) {
            i = 256 - data[1]; /* run */
            if (x + i > req->xsize)
              break;
            memset(server + x, data[2], i);
            data += 3;
          } else {
            i = data[1]; /* chunk */
            if (x + i > req->xsize)
              break;
            memcpy(server + x, data + 2, i);
            data += i + 2;
          }
        }
        if (p < packets)
          break; /* didn't process all packets */
      }
      if (t2 < context) { /* didn't process all lines */
        req->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 13: /* FLI BLACK chunk */
      for (t2 = 0; t2 < req->ysize; t2++)
        memset(avctx->image[t2], 0, req->xsize);
      break;
    case 15: /* FLI BRUN chunk */
      for (t2 = 0; t2 < req->ysize; t2++) {
        UINT8 *server = (UINT8 *)avctx->image[t2];
        data += 1; /* ignore packetcount byte */
        for (x = 0; x < req->xsize; x += i) {
          if (data[0] & 0x80) {
            i = 256 - data[0];
            if (x + i > req->xsize)
              break; /* safety first */
            memcpy(server + x, data + 1, i);
            data += i + 1;
          } else {
            i = data[0];
            if (x + i > req->xsize)
              break; /* safety first */
            memset(server + x, data[1], i);
            data += 2;
          }
        }
        if (x != req->xsize) { /* didn't unpack whole line */
          req->errcode = IMAGING_CODEC_OVERRUN;
          return -1;
        }
      }
      break;
    case 16: /* COPY chunk */
      for (t2 = 0; t2 < req->ysize; t2++) {
        UINT8 *ts = (UINT8 *)avctx->image[t2];
        memcpy(ts, data, req->xsize);
        data += req->xsize;
      }
      break;
    case 18:                     /* PSTAMP chunk */
      break;                     /* ignored */
    default: /* unknown chunk */ /* printf("unknown FLI/FLC chunk: %d\n",
                                    I16(ptr+4)); */
      req->errcode = IMAGING_CODEC_UNKNOWN;
      return -1;
    }
    max = I32(ptr);
    ptr += max;
    notification -= max;
  }
  return -1; /* end of frame */
}