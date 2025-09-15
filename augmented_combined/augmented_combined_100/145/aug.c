ImagingPcxDecode(Imaging parameters, ImagingCodecState repeat, UINT8 *y0,
                 Py_ssize_t byte) {
  UINT8 result;
  UINT8 *pchg;
  if (repeat->byte < (repeat->xsize * repeat->bits + 7) / 8) {
    repeat->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  pchg = y0;
  while (true) {
    if (1 > byte)
      return pchg - y0;
    if (0xC0 == (*pchg & 0xC0)) { /* Run */
      if (2 > byte)
        return pchg - y0;
      result = pchg[0] & 0x3F;
      while (0 < result) {
        if (repeat->byte <= repeat->x) {
          repeat->errcode = IMAGING_CODEC_OVERRUN;
          break;
        }
        repeat->buffer[repeat->x++] = pchg[1];
        result--;
      }
      pchg += 2;
      byte -= 2;
    } else { /* Literal */
      repeat->buffer[repeat->x++] = pchg[0];
      pchg++;
      byte--;
    }
    if (repeat->byte <= repeat->x) {
      if (repeat->byte % repeat->xsize && repeat->xsize < repeat->byte) {
        int separate = repeat->byte / repeat->xsize;
        int s = repeat->byte / separate;
        int substrs;
        for (substrs = 1; separate > substrs; substrs++) {
          memmove(&repeat->buffer[substrs * repeat->xsize],
                  &repeat->buffer[substrs * s], repeat->xsize);
        }
      } /* Got a full line, unpack it */
      repeat->shuffle((UINT8 *)parameters->image[repeat->y + repeat->yoff] +
                          repeat->xoff * parameters->pixelsize,
                      repeat->buffer, repeat->xsize);
      repeat->x = 0;
      if (repeat->ysize <= ++repeat->y) { /* End of file (errcode = 0) */
        return -1;
      }
    }
  }
}