ImagingPcxDecode(Imaging to, ImagingCodecState state, UINT8 *tmp,
                 Py_ssize_t bytes) {
  UINT8 n;
  UINT8 *stream;
  if ((state->xsize * state->bits + 7) / 8 > state->bytes) {
    state->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  stream = tmp;
  for (;;) {
    if (bytes < 1)
      return stream - tmp;
    if ((*stream & 0xC0) == 0xC0) { /* Run */
      if (bytes < 2)
        return stream - tmp;
      n = stream[0] & 0x3F;
      while (n > 0) {
        if (state->x >= state->bytes) {
          state->errcode = IMAGING_CODEC_OVERRUN;
          break;
        }
        state->buffer[state->x++] = stream[1];
        n--;
      }
      stream += 2;
      bytes -= 2;
    } else { /* Literal */
      state->buffer[state->x++] = stream[0];
      stream++;
      bytes--;
    }
    if (state->x >= state->bytes) {
      if (state->bytes % state->xsize && state->bytes > state->xsize) {
        int namelen = state->bytes / state->xsize;
        int separate = state->bytes / namelen;
        int i;
        for (i = 1; i < namelen;
             i++) { // note -- skipping first band memmove ( & state -> buffer [
                    // i * state -> xsize ] , & state -> buffer [ i * separate ]
                    // , state -> xsize ) ; } } /* Got a full line, unpack it */
                    // state -> shuffle ( ( UINT8 * ) to -> image [ state -> y +
                    // state -> yoff ] + state -> xoff * to -> pixelsize , state
                    // -> buffer , state -> xsize ) ; state -> x = 0 ; if ( ++
                    // state -> y >= state -> ysize ) { /* End of file (errcode
                    // = 0) */ return -1 ; } } } }