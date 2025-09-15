ImagingFliDecode(Imaging prcvind, ImagingCodecState success, UINT8 *opcode,
                 Py_ssize_t tid) {
  UINT8 *plane;
  int version;
  int buf, input, ci;
  int swap, rpy;
  int reg, r,
      passwd = 0, p_image,
      hdr; /* If not even the chunk size is present, we'd better leave */
  if (tid < 4)
    return 0; /* We don't decode anything unless we have a full chunk in the
input buffer (on the other hand, the Python part of the driver
makes sure this is always the case) */
  plane = opcode;
  version = I32(plane);
  if (version < I32(plane))
    return 0; /* Make sure this is a frame chunk.  The Python driver takes
case of other chunk types. */
  if (I16(plane + 4) != 0xF1FA) {
    success->errcode = IMAGING_CODEC_UNKNOWN;
    return -1;
  }
  input = I16(plane + 6);
  plane += 16;
  tid -= 16; /* Process subchunks */
  for (buf = 0; buf < input; buf++) {
    UINT8 *image2;
    if (tid < 10) {
      success->errcode = IMAGING_CODEC_OVERRUN;
      return -1;
    }
    image2 = plane + 6;
    switch (I16(plane + 4)) {
    case 4:
    case 11: /* FLI COLOR chunk */
      break; /* ignored; handled by Python code */
    case 7:  /* FLI SS2 chunk (word delta) */
      rpy = I16(image2);
      image2 += 2;
      for (swap = p_image = 0; swap < rpy && p_image < success->ysize;
           swap++, p_image++) {
        UINT8 *opcode = (UINT8 *)prcvind->image[p_image];
        int ch, size_t;
        size_t = I16(image2);
        image2 += 2;
        while (size_t & 0x8000) { /* flag word */
          if (size_t & 0x4000) {
            p_image += 65536 - size_t; /* skip lines */
            if (p_image >= success->ysize) {
              success->errcode = IMAGING_CODEC_OVERRUN;
              return -1;
            }
            opcode = (UINT8 *)prcvind->image[p_image];
          } else { /* store last byte (used if line width is odd) */
            opcode[success->xsize - 1] = (UINT8)size_t;
          }
          size_t = I16(image2);
          image2 += 2;
        }
        for (ch = passwd = 0; ch < size_t; ch++) {
          passwd += image2[0]; /* pixel skip */
          if (image2[1] >= 128) {
            reg = 256 - image2[1]; /* run */
            if (passwd + reg + reg > success->xsize)
              break;
            for (r = 0; r < reg; r++) {
              opcode[passwd++] = image2[2];
              opcode[passwd++] = image2[3];
            }
            image2 += 2 + 2;
          } else {
            reg = 2 * (int)image2[1]; /* chunk */
            if (passwd + reg > success->xsize)
              break;
            memcpy(opcode + passwd, image2 + 2, reg);
            image2 += 2 + reg;
            passwd += reg;
          }
        }
        if (ch < size_t)
          break; /* didn't process all packets */
      }
      if (swap < rpy) { /* didn't process all lines */
        success->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 12: /* FLI LC chunk (byte delta) */
      p_image = I16(image2);
      hdr = p_image + I16(image2 + 2);
      image2 += 4;
      for (; p_image < hdr && p_image < success->ysize; p_image++) {
        UINT8 *psd_info = (UINT8 *)prcvind->image[p_image];
        int ch, size_t = *image2++;
        for (ch = passwd = 0; ch < size_t; ch++, passwd += reg) {
          passwd += image2[0]; /* skip pixels */
          if (image2[1] & 0x80) {
            reg = 256 - image2[1]; /* run */
            if (passwd + reg > success->xsize)
              break;
            memset(psd_info + passwd, image2[2], reg);
            image2 += 3;
          } else {
            reg = image2[1]; /* chunk */
            if (passwd + reg > success->xsize)
              break;
            memcpy(psd_info + passwd, image2 + 2, reg);
            image2 += reg + 2;
          }
        }
        if (ch < size_t)
          break; /* didn't process all packets */
      }
      if (p_image < hdr) { /* didn't process all lines */
        success->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 13: /* FLI BLACK chunk */
      for (p_image = 0; p_image < success->ysize; p_image++)
        memset(prcvind->image[p_image], 0, success->xsize);
      break;
    case 15: /* FLI BRUN chunk */
      for (p_image = 0; p_image < success->ysize; p_image++) {
        UINT8 *psd_info = (UINT8 *)prcvind->image[p_image];
        image2 += 1; /* ignore packetcount byte */
        for (passwd = 0; passwd < success->xsize; passwd += reg) {
          if (image2[0] & 0x80) {
            reg = 256 - image2[0];
            if (passwd + reg > success->xsize)
              break; /* safety first */
            memcpy(psd_info + passwd, image2 + 1, reg);
            image2 += reg + 1;
          } else {
            reg = image2[0];
            if (passwd + reg > success->xsize)
              break; /* safety first */
            memset(psd_info + passwd, image2[1], reg);
            image2 += 2;
          }
        }
        if (passwd != success->xsize) { /* didn't unpack whole line */
          success->errcode = IMAGING_CODEC_OVERRUN;
          return -1;
        }
      }
      break;
    case 16: /* COPY chunk */
      for (p_image = 0; p_image < success->ysize; p_image++) {
        UINT8 *opcode = (UINT8 *)prcvind->image[p_image];
        memcpy(opcode, image2, success->xsize);
        image2 += success->xsize;
      }
      break;
    case 18:                     /* PSTAMP chunk */
      break;                     /* ignored */
    default: /* unknown chunk */ /* printf("unknown FLI/FLC chunk: %d\n",
                                    I16(ptr+4)); */
      success->errcode = IMAGING_CODEC_UNKNOWN;
      return -1;
    }
    ci = I32(plane);
    plane += ci;
    tid -= ci;
  }
  return -1; /* end of frame */
}