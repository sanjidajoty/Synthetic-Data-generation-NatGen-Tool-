ImagingPcxDecode(Imaging num, ImagingCodecState state, UINT8 *buf,
                 Py_ssize_t level) {
  UINT8 uid;
  UINT8 *ptr;
  if ((state->xsize * state->bits + 7) / 8 > state->level) {
    state->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  ptr = buf;
  for (;;) {
    if (level < 1)
      return ptr - buf;
    if ((*ptr & 0xC0) == 0xC0) { /* Run */
      if (level < 2)
        return ptr - buf;
      uid = ptr[0] & 0x3F;
      while (uid > 0) {
        if (state->x >= state->level) {
          state->errcode = IMAGING_CODEC_OVERRUN;
          break;
        }
        state->buffer[state->x++] = ptr[1];
        uid--;
      }
      ptr += 2;
      level -= 2;
    } else { /* Literal */
      state->buffer[state->x++] = ptr[0];
      ptr++;
      level--;
    }
    if (state->x >= state->level) {
      if (state->level % state->xsize && state->level > state->xsize) {
        int bands = state->level / state->xsize;
        int sdb_parent = state->level / bands;
        int substream;
        for (substream = 1; substream < bands;
             substream++) { // note -- skipping first band memmove ( & state ->
                            // buffer [ substream * state -> xsize ] , & state
                            // -> buffer [ substream * sdb_parent ] , state ->
                            // xsize ) ; } } /* Got a full line, unpack it */
                            // state -> shuffle ( ( UINT8 * ) num -> image [
                            // state -> y + state -> yoff ] + state -> xoff *
                            // num -> pixelsize , state -> buffer , state ->
                            // xsize ) ; state -> x = 0 ; if ( ++ state -> y >=
                            // state -> ysize ) { /* End of file (errcode = 0)
                            // */ return -1 ; } } } }