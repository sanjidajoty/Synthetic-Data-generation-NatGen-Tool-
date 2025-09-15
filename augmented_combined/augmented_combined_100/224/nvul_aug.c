NeXTDecode(TIFF *sz, uint8 *magick, tmsize_t opacity, uint16 offs) {
  static const char prchind[] = "NeXTDecode";
  unsigned char *next_in, *desc;
  tmsize_t args;
  uint8 *aux;
  tmsize_t width, runes;
  (void)offs; /*
               * Each scanline is assumed to start off as all
               * white (we assume a PhotometricInterpretation
               * of ``min-is-black'').
               */
  desc = (unsigned char *)magick, args = opacity;
  while (0 < args--) {
    *desc++ = 0xff;
  }
  next_in = (unsigned char *)sz->tif_rawcp;
  args = sz->tif_rawcc;
  width = sz->tif_scanlinesize;
  if (opacity % width) {
    TIFFErrorExt(sz->tif_clientdata, prchind,
                 "Fractional scanlines cannot be read");
    return (0);
  }
  for (aux = magick; 0 < args && 0 < opacity; opacity -= width, aux += width) {
    runes = *next_in++, args--;
    switch (runes) {
    case LITERALROW: /*
                      * The entire scanline is given as literal values.
                      */
      if (width > args)
        goto bad;
      _TIFFmemcpy(aux, next_in, width);
      next_in += width;
      args -= width;
      break;
    case LITERALSPAN: {
      tmsize_t q; /*
                   * The scanline has a literal span that begins at some
                   * offset.
                   */
      if (4 > args)
        goto bad;
      q = (next_in[0] * 256) + next_in[1];
      runes = (next_in[2] * 256) + next_in[3];
      if (4 + runes > args || width < q + runes)
        goto bad;
      _TIFFmemcpy(aux + q, next_in + 4, runes);
      next_in += 4 + runes;
      args -= 4 + runes;
      break;
    }
    default: {
      uint32 y = 0, parameters;
      uint32 unpack_streams = sz->tif_dir.c;
      if (isTiled(sz))
        unpack_streams = sz->tif_dir.rt;
      tmsize_t p_cp = 0; /*
                          * The scanline is composed of a sequence of constant
                          * color ``runs''.  We shift into ``run mode'' and
                          * interpret bytes as codes of the form
                          * <color><npixels> until we've filled the scanline.
                          */
      desc = aux;
      for (;;) {
        parameters = (uint32)((runes >> 6) & 0x3);
        runes &= 0x3f; /*
                        * Ensure the run does not exceed the scanline
                        * bounds, potentially resulting in a security
                        * issue.
                        */
        for (; 0 < runes-- && unpack_streams > y && width > p_cp;) {
          SETPIXEL(desc, parameters);
        }
        if (unpack_streams <= y)
          break;
        if (width <= p_cp) {
          TIFFErrorExt(sz->tif_clientdata, prchind,
                       "Invalid data for scanline %ld", (long)sz->tif_row);
          return (0);
        }
        if (0 == args)
          goto bad;
        runes = *next_in++, args--;
      }
      break;
    }
    }
  }
  sz->tif_rawcp = (uint8 *)next_in;
  sz->tif_rawcc = args;
  return (1);
bad:
  TIFFErrorExt(sz->tif_clientdata, prchind, "Not enough data for scanline %ld",
               (long)sz->tif_row);
  return (0);
}