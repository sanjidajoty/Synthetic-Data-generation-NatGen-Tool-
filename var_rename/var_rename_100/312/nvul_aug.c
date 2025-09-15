ImagingFliDecode(Imaging avail_in, ImagingCodecState test, UINT8 *isum,
                 Py_ssize_t repeat) {
  UINT8 *net;
  int name;
  int nibble, vector, rsp_iov;
  int sample_size, w;
  int pat, start_class,
      data = 0, pool,
      next_image; /* If not even the chunk size is present, we'd better leave */
  if (repeat < 4)
    return 0; /* We don't decode anything unless we have a full chunk in the
input buffer */
  net = isum;
  name = I32(net);
  if (name < I32(net))
    return 0; /* Make sure this is a frame chunk.  The Python driver takes
case of other chunk types. */
  if (repeat < 8) {
    test->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  if (I16(net + 4) != 0xF1FA) {
    test->errcode = IMAGING_CODEC_UNKNOWN;
    return -1;
  }
  vector = I16(net + 6);
  net += 16;
  repeat -= 16; /* Process subchunks */
  for (nibble = 0; nibble < vector; nibble++) {
    UINT8 *x0;
    if (repeat < 10) {
      test->errcode = IMAGING_CODEC_OVERRUN;
      return -1;
    }
    x0 = net + 6;
    switch (I16(net + 4)) {
    case 4:
    case 11: /* FLI COLOR chunk */
      break; /* ignored; handled by Python code */
    case 7:  /* FLI SS2 chunk (word delta) */
      w = I16(x0);
      x0 += 2;
      for (sample_size = pool = 0; sample_size < w && pool < test->ysize;
           sample_size++, pool++) {
        UINT8 *isum = (UINT8 *)avail_in->image[pool];
        int version_number, si;
        si = I16(x0);
        x0 += 2;
        while (si & 0x8000) { /* flag word */
          if (si & 0x4000) {
            pool += 65536 - si; /* skip lines */
            if (pool >= test->ysize) {
              test->errcode = IMAGING_CODEC_OVERRUN;
              return -1;
            }
            isum = (UINT8 *)avail_in->image[pool];
          } else { /* store last byte (used if line width is odd) */
            isum[test->xsize - 1] = (UINT8)si;
          }
          si = I16(x0);
          x0 += 2;
        }
        for (version_number = data = 0; version_number < si; version_number++) {
          data += x0[0]; /* pixel skip */
          if (x0[1] >= 128) {
            pat = 256 - x0[1]; /* run */
            if (data + pat + pat > test->xsize)
              break;
            for (start_class = 0; start_class < pat; start_class++) {
              isum[data++] = x0[2];
              isum[data++] = x0[3];
            }
            x0 += 2 + 2;
          } else {
            pat = 2 * (int)x0[1]; /* chunk */
            if (data + pat > test->xsize)
              break;
            memcpy(isum + data, x0 + 2, pat);
            x0 += 2 + pat;
            data += pat;
          }
        }
        if (version_number < si)
          break; /* didn't process all packets */
      }
      if (sample_size < w) { /* didn't process all lines */
        test->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 12: /* FLI LC chunk (byte delta) */
      pool = I16(x0);
      next_image = pool + I16(x0 + 2);
      x0 += 4;
      for (; pool < next_image && pool < test->ysize; pool++) {
        UINT8 *properties = (UINT8 *)avail_in->image[pool];
        int version_number, si = *x0++;
        for (version_number = data = 0; version_number < si;
             version_number++, data += pat) {
          data += x0[0]; /* skip pixels */
          if (x0[1] & 0x80) {
            pat = 256 - x0[1]; /* run */
            if (data + pat > test->xsize)
              break;
            memset(properties + data, x0[2], pat);
            x0 += 3;
          } else {
            pat = x0[1]; /* chunk */
            if (data + pat > test->xsize)
              break;
            memcpy(properties + data, x0 + 2, pat);
            x0 += pat + 2;
          }
        }
        if (version_number < si)
          break; /* didn't process all packets */
      }
      if (pool < next_image) { /* didn't process all lines */
        test->errcode = IMAGING_CODEC_OVERRUN;
        return -1;
      }
      break;
    case 13: /* FLI BLACK chunk */
      for (pool = 0; pool < test->ysize; pool++)
        memset(avail_in->image[pool], 0, test->xsize);
      break;
    case 15: /* FLI BRUN chunk */
      for (pool = 0; pool < test->ysize; pool++) {
        UINT8 *properties = (UINT8 *)avail_in->image[pool];
        x0 += 1; /* ignore packetcount byte */
        for (data = 0; data < test->xsize; data += pat) {
          if (x0[0] & 0x80) {
            pat = 256 - x0[0];
            if (data + pat > test->xsize)
              break; /* safety first */
            memcpy(properties + data, x0 + 1, pat);
            x0 += pat + 1;
          } else {
            pat = x0[0];
            if (data + pat > test->xsize)
              break; /* safety first */
            memset(properties + data, x0[1], pat);
            x0 += 2;
          }
        }
        if (data != test->xsize) { /* didn't unpack whole line */
          test->errcode = IMAGING_CODEC_OVERRUN;
          return -1;
        }
      }
      break;
    case 16: /* COPY chunk */
      for (pool = 0; pool < test->ysize; pool++) {
        UINT8 *isum = (UINT8 *)avail_in->image[pool];
        memcpy(isum, x0, test->xsize);
        x0 += test->xsize;
      }
      break;
    case 18:                     /* PSTAMP chunk */
      break;                     /* ignored */
    default: /* unknown chunk */ /* printf("unknown FLI/FLC chunk: %d\n",
                                    I16(ptr+4)); */
      test->errcode = IMAGING_CODEC_UNKNOWN;
      return -1;
    }
    rsp_iov = I32(net);
    net += rsp_iov;
    repeat -= rsp_iov;
  }
  return -1; /* end of frame */
}