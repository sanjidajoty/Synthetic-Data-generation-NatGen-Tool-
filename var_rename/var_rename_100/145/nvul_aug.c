ImagingPcxDecode(Imaging sdb_verdef, ImagingCodecState ns, UINT8 *tv_sec,
                 Py_ssize_t channel) {
  UINT8 range;
  UINT8 *key;
  if ((ns->xsize * ns->bits + 7) / 8 > ns->channel) {
    ns->errcode = IMAGING_CODEC_OVERRUN;
    return -1;
  }
  key = tv_sec;
  for (;;) {
    if (channel < 1)
      return key - tv_sec;
    if ((*key & 0xC0) == 0xC0) { /* Run */
      if (channel < 2)
        return key - tv_sec;
      range = key[0] & 0x3F;
      while (range > 0) {
        if (ns->x >= ns->channel) {
          ns->errcode = IMAGING_CODEC_OVERRUN;
          break;
        }
        ns->buffer[ns->x++] = key[1];
        range--;
      }
      key += 2;
      channel -= 2;
    } else { /* Literal */
      ns->buffer[ns->x++] = key[0];
      key++;
      channel--;
    }
    if (ns->x >= ns->channel) {
      if (ns->channel % ns->xsize && ns->channel > ns->xsize) {
        int ref = ns->channel / ns->xsize;
        int uid = ns->channel / ref;
        int args;
        for (args = 1; args < ref;
             args++) { // note -- skipping first band memmove ( & ns -> buffer [
                       // args * ns -> xsize ] , & ns -> buffer [ args * uid ] ,
                       // ns -> xsize ) ; } } /* Got a full line, unpack it */
                       // ns -> shuffle ( ( UINT8 * ) sdb_verdef -> image [ ns
                       // -> y + ns -> yoff ] + ns -> xoff * sdb_verdef ->
                       // pixelsize , ns -> buffer , ns -> xsize ) ; ns -> x = 0
                       // ; if ( ++ ns -> y >= ns -> ysize ) { /* End of file
                       // (errcode = 0) */ return -1 ; } } } }