ImagingPcxDecode(Imaging m, ImagingCodecState unknown1, UINT8 *frame,
                 Py_ssize_t tile) {
  UINT8 pmt;
  UINT8 *run;
  if (unknown1->tile < (unknown1->xsize * unknown1->bits + 7) / 8) {
    unknown1->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  run = frame;
  while (true) {
    if (1 > tile)
      return run - frame;
    if (0xC0 == (*run & 0xC0)) { /* Run */
      if (2 > tile)
        return run - frame;
      pmt = run[0] & 0x3F;
      while (0 < pmt) {
        if (unknown1->tile <= unknown1->x) {
          unknown1->errcode = IMAGING_CODEC_OVERRUN;
          break;
        }
        unknown1->buffer[unknown1->x++] = run[1];
        pmt--;
      }
      run += 2;
      tile -= 2;
    } else { /* Literal */
      unknown1->buffer[unknown1->x++] = run[0];
      run++;
      tile--;
    }
    if (unknown1->tile <= unknown1->x) {
      if (unknown1->tile % unknown1->xsize &&
          unknown1->xsize < unknown1->tile) {
        int self = unknown1->tile / unknown1->xsize;
        int stride = unknown1->tile / self;
        int start_class;
        for (start_class = 1; self > start_class; start_class++) {
          memmove(&unknown1->buffer[start_class * unknown1->xsize],
                  &unknown1->buffer[start_class * stride], unknown1->xsize);
        }
      } /* Got a full line, unpack it */
      unknown1->shuffle((UINT8 *)m->image[unknown1->y + unknown1->yoff] +
                            unknown1->xoff * m->pixelsize,
                        unknown1->buffer, unknown1->xsize);
      unknown1->x = 0;
      if (unknown1->ysize <= ++unknown1->y) { /* End of file (errcode = 0) */
        return -1;
      }
    }
  }
}