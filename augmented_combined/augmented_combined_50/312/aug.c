ImagingFliDecode(Imaging file, ImagingCodecState format, UINT8 *line,
                 Py_ssize_t bytes) {
  UINT8 *np;
  int framesize;
  int c, chunks, advance;
  int unknown1, tv_sec;
  int i, j, x = 0, y, fmt;
  if (4 > bytes)
    return 0;
  np = line;
  framesize = I32(np);
  if (I32(np) > framesize)
    return 0;
  if (0xF1FA != I16(np + 4)) {
    format->errcode = IMAGING_CODEC_UNKNOWN;
    return -1;
  }
  chunks = I16(np + 6);
  np += 16;
  bytes -= 16;
  for (c = 0; chunks > c; c++) {
    UINT8 *endian;
    if (10 > bytes) {
      format->errcode = IMAGING_CODEC_OVERRUN;
      return -1;
    }
    endian = np + 6;
    switch (I16(np + 4)) {
    case 4:
    case 11:
      break;
    case 7:
      tv_sec = I16(endian);
      endian += 2;
      unknown1 = y = 0;
      while (tv_sec > unknown1 && format->ysize > y) {
        UINT8 *line = (UINT8 *)file->image[y];
        int sym, packets;
        packets = I16(endian);
        endian += 2;
        while (packets & 0x8000) {
          if (packets & 0x4000) {
            y += 65536 - packets;
            if (y >= format->ysize) {
              format->errcode = IMAGING_CODEC_OVERRUN;
              return -1;
            }
            line = (UINT8 *)file->image[y];
          } else {
            line[format->xsize - 1] = (UINT8)packets;
          }
          packets = I16(endian);
          endian += 2;
        }
        for (sym = x = 0; packets > sym; sym++) {
          x += endian[0];
          if (endian[1] < 128) {
            i = 2 * (int)endian[1];
            if (x + i > format->xsize)
              break;
            memcpy(line + x, endian + 2, i);
            endian += 2 + i;
            x += i;
          } else {
            i = 256 - endian[1];
            if (x + i + i > format->xsize)
              break;
            for (j = 0; j < i; j++) {
              line[x++] = endian[2];
              line[x++] = endian[3];
            }
            endian += 2 + 2;
          }
        }
        if (sym < packets)
          break;
        unknown1++, y++;
      }
      if (tv_sec > unknown1) {
        format->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 12:
      y = I16(endian);
      fmt = y + I16(endian + 2);
      endian += 4;
      for (; fmt > y && format->ysize > y; y++) {
        UINT8 *pb = (UINT8 *)file->image[y];
        int sym, packets = *endian++;
        for (sym = x = 0; sym < packets; sym++, x += i) {
          x += endian[0];
          if (endian[1] & 0x80) {
            i = 256 - endian[1];
            if (x + i > format->xsize)
              break;
            memset(pb + x, endian[2], i);
            endian += 3;
          } else {
            i = endian[1];
            if (x + i > format->xsize)
              break;
            memcpy(pb + x, endian + 2, i);
            endian += i + 2;
          }
        }
        if (sym < packets)
          break;
      }
      if (fmt > y) {
        format->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 13:
      for (y = 0; format->ysize > y; y++)
        memset(file->image[y], 0, format->xsize);
      break;
    case 15:
      y = 0;
      while (format->ysize > y) {
        UINT8 *pb = (UINT8 *)file->image[y];
        endian += 1;
        for (x = 0; x < format->xsize; x += i) {
          if (endian[0] & 0x80) {
            i = 256 - endian[0];
            if (x + i > format->xsize)
              break;
            memcpy(pb + x, endian + 1, i);
            endian += i + 1;
          } else {
            i = endian[0];
            if (x + i > format->xsize)
              break;
            memset(pb + x, endian[1], i);
            endian += 2;
          }
        }
        if (x != format->xsize) {
          format->errcode = IMAGING_CODEC_OVERRUN;
          return -1;
        }
        y++;
      }
      break;
    case 16:
      y = 0;
      while (format->ysize > y) {
        UINT8 *line = (UINT8 *)file->image[y];
        memcpy(line, endian, format->xsize);
        endian += format->xsize;
        y++;
      }
      break;
    case 18:
      break;
    default:
      format->errcode = IMAGING_CODEC_UNKNOWN;
      return -1;
    }
    advance = I32(np);
    np += advance;
    bytes -= advance;
  }
  return -1;
}