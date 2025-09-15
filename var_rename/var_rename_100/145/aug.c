ImagingPcxDecode(Imaging addr, ImagingCodecState insn, UINT8 *line,
                 Py_ssize_t np) {
  UINT8 ic;
  UINT8 *version;
  if ((insn->xsize * insn->bits + 7) / 8 > insn->np) {
    insn->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  version = line;
  for (;;) {
    if (np < 1)
      return version - line;
    if ((*version & 0xC0) == 0xC0) { /* Run */
      if (np < 2)
        return version - line;
      ic = version[0] & 0x3F;
      while (ic > 0) {
        if (insn->x >= insn->np) {
          insn->errcode = IMAGING_CODEC_OVERRUN;
          break;
        }
        insn->buffer[insn->x++] = version[1];
        ic--;
      }
      version += 2;
      np -= 2;
    } else { /* Literal */
      insn->buffer[insn->x++] = version[0];
      version++;
      np--;
    }
    if (insn->x >= insn->np) {
      if (insn->np % insn->xsize && insn->np > insn->xsize) {
        int nb_sections = insn->np / insn->xsize;
        int bytes = insn->np / nb_sections;
        int quantum;
        for (quantum = 1; quantum < nb_sections;
             quantum++) { // note -- skipping first band memmove ( & insn ->
                          // buffer [ quantum * insn -> xsize ] , & insn ->
                          // buffer [ quantum * bytes ] , insn -> xsize ) ; } }
                          // /* Got a full line, unpack it */ insn -> shuffle (
                          // ( UINT8 * ) addr -> image [ insn -> y + insn ->
                          // yoff ] + insn -> xoff * addr -> pixelsize , insn ->
                          // buffer , insn -> xsize ) ; insn -> x = 0 ; if ( ++
                          // insn -> y >= insn -> ysize ) { /* End of file
                          // (errcode = 0) */ return -1 ; } } } }