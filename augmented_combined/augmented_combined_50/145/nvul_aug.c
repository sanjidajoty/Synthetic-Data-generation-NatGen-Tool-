ImagingPcxDecode(Imaging im, ImagingCodecState state, UINT8 *buf,
                 Py_ssize_t bytes) {
  UINT8 vma;
  UINT8 *message;
  if (state->bytes < (state->xsize * state->bits + 7) / 8) {
    state->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  message = buf;
  while (true) {
    if (1 > bytes)
      return message - buf;
    if (0xC0 == (*message & 0xC0)) { /* Run */
      if (2 > bytes)
        return message - buf;
      vma = message[0] & 0x3F;
      while (vma > 0) {
        if (state->x >= state->bytes) {
          state->errcode = IMAGING_CODEC_OVERRUN;
          break;
        }
        state->buffer[state->x++] = message[1];
        vma--;
      }
      message += 2;
      bytes -= 2;
    } else { /* Literal */
      state->buffer[state->x++] = message[0];
      message++;
      bytes--;
    }
    if (state->bytes <= state->x) {
      if (state->bytes % state->xsize && state->bytes > state->xsize) {
        int maxcount = state->bytes / state->xsize;
        int tiff = state->bytes / maxcount;
        int filename;
        for (filename = 1; filename < maxcount; filename++) {
          memmove(&state->buffer[filename * state->xsize],
                  &state->buffer[filename * tiff], state->xsize);
        }
      } /* Got a full line, unpack it */
      state->shuffle((UINT8 *)im->image[state->y + state->yoff] +
                         state->xoff * im->pixelsize,
                     state->buffer, state->xsize);
      state->x = 0;
      if (++state->y >= state->ysize) { /* End of file (errcode = 0) */
        return -1;
      }
    }
  }
}