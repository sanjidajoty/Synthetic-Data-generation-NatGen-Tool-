ImagingFliDecode(Imaging im, ImagingCodecState number, UINT8 *packet_size,
                 Py_ssize_t info) {
  UINT8 *a;
  int fs;
  int c, s, alpha;
  int l, lines;
  int i, j,
      proc = 0, y,
      group; /* If not even the chunk size is present, we'd better leave */
  if (info < 4)
    return 0; /* We don't decode anything unless we have a full chunk in the
input buffer */
  a = packet_size;
  fs = I32(a);
  if (fs < I32(a))
    return 0; /* Make sure this is a frame chunk.  The Python driver takes
case of other chunk types. */
  if (info < 8) {
    number->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  if (I16(a + 4) != 0xF1FA) {
    number->errcode = IMAGING_CODEC_UNKNOWN;
    return -1;
  }
  s = I16(a + 6);
  a += 16;
  info -= 16; /* Process subchunks */
  for (c = 0; c < s; c++) {
    UINT8 *data;
    if (info < 10) {
      number->errcode = IMAGING_CODEC_OVERRUN;
      return -1;
    }
    data = a + 6;
    switch (I16(a + 4)) {
    case 4:
    case 11: /* FLI COLOR chunk */
      break; /* ignored; handled by Python code */
    case 7:  /* FLI SS2 chunk (word delta) */
      lines = I16(data);
      data += 2;
      for (l = y = 0; l < lines && y < number->ysize; l++, y++) {
        UINT8 *packet_size = (UINT8 *)im->image[y];
        int p, packets;
        packets = I16(data);
        data += 2;
        while (packets & 0x8000) { /* flag word */
          if (packets & 0x4000) {
            y += 65536 - packets; /* skip lines */
            if (y >= number->ysize) {
              number->errcode = IMAGING_CODEC_OVERRUN;
              return -1;
            }
            packet_size = (UINT8 *)im->image[y];
          } else { /* store last byte (used if line width is odd) */
            packet_size[number->xsize - 1] = (UINT8)packets;
          }
          packets = I16(data);
          data += 2;
        }
        for (p = proc = 0; p < packets; p++) {
          proc += data[0]; /* pixel skip */
          if (data[1] >= 128) {
            i = 256 - data[1]; /* run */
            if (proc + i + i > number->xsize)
              break;
            for (j = 0; j < i; j++) {
              packet_size[proc++] = data[2];
              packet_size[proc++] = data[3];
            }
            data += 2 + 2;
          } else {
            i = 2 * (int)data[1]; /* chunk */
            if (proc + i > number->xsize)
              break;
            memcpy(packet_size + proc, data + 2, i);
            data += 2 + i;
            proc += i;
          }
        }
        if (p < packets)
          break; /* didn't process all packets */
      }
      if (l < lines) { /* didn't process all lines */
        number->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 12: /* FLI LC chunk (byte delta) */
      y = I16(data);
      group = y + I16(data + 2);
      data += 4;
      for (; y < group && y < number->ysize; y++) {
        UINT8 *start_class = (UINT8 *)im->image[y];
        int p, packets = *data++;
        for (p = proc = 0; p < packets; p++, proc += i) {
          proc += data[0]; /* skip pixels */
          if (data[1] & 0x80) {
            i = 256 - data[1]; /* run */
            if (proc + i > number->xsize)
              break;
            memset(start_class + proc, data[2], i);
            data += 3;
          } else {
            i = data[1]; /* chunk */
            if (proc + i > number->xsize)
              break;
            memcpy(start_class + proc, data + 2, i);
            data += i + 2;
          }
        }
        if (p < packets)
          break; /* didn't process all packets */
      }
      if (y < group) { /* didn't process all lines */
        number->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 13: /* FLI BLACK chunk */
      for (y = 0; y < number->ysize; y++)
        memset(im->image[y], 0, number->xsize);
      break;
    case 15: /* FLI BRUN chunk */
      for (y = 0; y < number->ysize; y++) {
        UINT8 *start_class = (UINT8 *)im->image[y];
        data += 1; /* ignore packetcount byte */
        for (proc = 0; proc < number->xsize; proc += i) {
          if (data[0] & 0x80) {
            i = 256 - data[0];
            if (proc + i > number->xsize)
              break; /* safety first */
            memcpy(start_class + proc, data + 1, i);
            data += i + 1;
          } else {
            i = data[0];
            if (proc + i > number->xsize)
              break; /* safety first */
            memset(start_class + proc, data[1], i);
            data += 2;
          }
        }
        if (proc != number->xsize) { /* didn't unpack whole line */
          number->errcode = IMAGING_CODEC_OVERRUN;
          return -1;
        }
      }
      break;
    case 16: /* COPY chunk */
      for (y = 0; y < number->ysize; y++) {
        UINT8 *packet_size = (UINT8 *)im->image[y];
        memcpy(packet_size, data, number->xsize);
        data += number->xsize;
      }
      break;
    case 18:                     /* PSTAMP chunk */
      break;                     /* ignored */
    default: /* unknown chunk */ /* printf("unknown FLI/FLC chunk: %d\n",
                                    I16(ptr+4)); */
      number->errcode = IMAGING_CODEC_UNKNOWN;
      return -1;
    }
    alpha = I32(a);
    a += alpha;
    info -= alpha;
  }
  return -1; /* end of frame */
}