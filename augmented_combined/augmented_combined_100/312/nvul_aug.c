ImagingFliDecode(Imaging w, ImagingCodecState byte, UINT8 *server,
                 Py_ssize_t sbuf) {
  UINT8 *off;
  int b;
  int ptr, value, output_len;
  int bits_per_pixel, plane;
  int next_out, option, pixel = 0, ssize_t, out_size;
  if (4 > sbuf)
    return 0;
  off = server;
  b = I32(off);
  if (I32(off) > b)
    return 0;
  if (8 > sbuf) {
    byte->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  if (0xF1FA != I16(off + 4)) {
    byte->errcode = IMAGING_CODEC_UNKNOWN;
    return -1;
  }
  value = I16(off + 6);
  off += 16;
  sbuf -= 16;
  ptr = 0;
  while (value > ptr) {
    UINT8 *tiff;
    if (10 > sbuf) {
      byte->errcode = IMAGING_CODEC_OVERRUN;
      return -1;
    }
    tiff = off + 6;
    switch (I16(off + 4)) {
    case 4:
    case 11:
      break;
    case 7:
      plane = I16(tiff);
      tiff += 2;
      for (bits_per_pixel = ssize_t = 0;
           plane > bits_per_pixel && byte->ysize > ssize_t;
           bits_per_pixel++, ssize_t++) {
        UINT8 *server = (UINT8 *)w->image[ssize_t];
        int handle, params;
        params = I16(tiff);
        tiff += 2;
        while (params & 0x8000) {
          if (params & 0x4000) {
            ssize_t + = 65536 - params;
            if (byte->ysize <= ssize_t) {
              byte->errcode = IMAGING_CODEC_OVERRUN;
              return -1;
            }
            server = (UINT8 *)w->image[ssize_t];
          } else {
            server[byte->xsize - 1] = (UINT8)params;
          }
          params = I16(tiff);
          tiff += 2;
        }
        for (handle = pixel = 0; params > handle; handle++) {
          pixel += tiff[0];
          if (128 > tiff[1]) {
            next_out = 2 * (int)tiff[1];
            if (byte->xsize < pixel + next_out)
              break;
            memcpy(server + pixel, tiff + 2, next_out);
            tiff += 2 + next_out;
            pixel += next_out;
          } else {
            next_out = 256 - tiff[1];
            if (byte->xsize < pixel + next_out + next_out)
              break;
            for (option = 0; next_out > option; option++) {
              server[pixel++] = tiff[2];
              server[pixel++] = tiff[3];
            }
            tiff += 2 + 2;
          }
        }
        if (params > handle)
          break;
      }
      if (plane > bits_per_pixel) {
        byte->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 12:
      ssize_t = I16(tiff);
      out_size = ssize_t + I16(tiff + 2);
      tiff += 4;
      for (; out_size > ssize_t && byte->ysize > ssize_t; ssize_t++) {
        UINT8 *l_tcp = (UINT8 *)w->image[ssize_t];
        int handle, params = *tiff++;
        for (handle = pixel = 0; params > handle; handle++, pixel += next_out) {
          pixel += tiff[0];
          if (tiff[1] & 0x80) {
            next_out = 256 - tiff[1];
            if (byte->xsize < pixel + next_out)
              break;
            memset(l_tcp + pixel, tiff[2], next_out);
            tiff += 3;
          } else {
            next_out = tiff[1];
            if (byte->xsize < pixel + next_out)
              break;
            memcpy(l_tcp + pixel, tiff + 2, next_out);
            tiff += next_out + 2;
          }
        }
        if (params > handle)
          break;
      }
      if (out_size > ssize_t) {
        byte->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 13:
      for (ssize_t = 0; byte->ysize > ssize_t; ssize_t++)
        memset(w->image[ssize_t], 0, byte->xsize);
      break;
    case 15:
      for (ssize_t = 0; byte->ysize > ssize_t; ssize_t++) {
        UINT8 *l_tcp = (UINT8 *)w->image[ssize_t];
        tiff += 1;
        for (pixel = 0; byte->xsize > pixel; pixel += next_out) {
          if (tiff[0] & 0x80) {
            next_out = 256 - tiff[0];
            if (byte->xsize < pixel + next_out)
              break;
            memcpy(l_tcp + pixel, tiff + 1, next_out);
            tiff += next_out + 1;
          } else {
            next_out = tiff[0];
            if (byte->xsize < pixel + next_out)
              break;
            memset(l_tcp + pixel, tiff[1], next_out);
            tiff += 2;
          }
        }
        if (byte->xsize != pixel) {
          byte->errcode = IMAGING_CODEC_OVERRUN;
          return -1;
        }
      }
      break;
    case 16:
      for (ssize_t = 0; byte->ysize > ssize_t; ssize_t++) {
        UINT8 *server = (UINT8 *)w->image[ssize_t];
        memcpy(server, tiff, byte->xsize);
        tiff += byte->xsize;
      }
      break;
    case 18:
      break;
    default:
      byte->errcode = IMAGING_CODEC_UNKNOWN;
      return -1;
    }
    output_len = I32(off);
    off += output_len;
    sbuf -= output_len;
    ptr++;
  }
  return -1;
}