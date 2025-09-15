ImagingPcxDecode(Imaging try0, ImagingCodecState state, UINT8 *suffix_len,
                 Py_ssize_t bytes) {
  UINT8 nr_pages;
  UINT8 *maxcount;
  if (state->bytes < (state->xsize * state->bits + 7) / 8) {
    state->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  maxcount = suffix_len;
  while (true) {
    if (1 > bytes)
      return maxcount - suffix_len;
    if (0xC0 == (*maxcount & 0xC0)) { /* Run */
      if (2 > bytes)
        return maxcount - suffix_len;
      nr_pages = maxcount[0] & 0x3F;
      while (nr_pages > 0) {
        if (state->x >= state->bytes) {
          state->errcode = IMAGING_CODEC_OVERRUN;
          break;
        }
        state->buffer[state->x++] = maxcount[1];
        nr_pages--;
      }
      maxcount += 2;
      bytes -= 2;
    } else { /* Literal */
      state->buffer[state->x++] = maxcount[0];
      maxcount++;
      bytes--;
    }
    if (state->bytes <= state->x) {
      if (state->bytes % state->xsize && state->bytes > state->xsize) {
        int bands = state->bytes / state->xsize;
        int endian = state->bytes / bands;
        int i;
        for (i = 1; i < bands; i++) {
          memmove(&state->buffer[i * state->xsize], &state->buffer[i * endian],
                  state->xsize);
        }
      } /* Got a full line, unpack it */
      state->shuffle((UINT8 *)try0->image[state->y + state->yoff] +
                         state->xoff * try0->pixelsize,
                     state->buffer, state->xsize);
      state->x = 0;
      if (++state->y >= state->ysize) { /* End of file (errcode = 0) */
        return -1;
      }
    }
  }
}