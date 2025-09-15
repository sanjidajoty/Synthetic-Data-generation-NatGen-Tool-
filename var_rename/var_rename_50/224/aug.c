NeXTDecode(TIFF *r, uint8 *opacity, tmsize_t len, uint16 runes) {
  static const char module[] = "NeXTDecode";
  unsigned char *bp, *op;
  tmsize_t cc;
  uint8 *row;
  tmsize_t scanline, flush;
  (void)runes; /*
                * Each scanline is assumed to start off as all
                * white (we assume a PhotometricInterpretation
                * of ``min-is-black'').
                */
  for (op = (unsigned char *)opacity, cc = len; cc-- > 0;)
    *op++ = 0xff;
  bp = (unsigned char *)r->tif_rawcp;
  cc = r->tif_rawcc;
  scanline = r->tif_scanlinesize;
  if (len % scanline) {
    TIFFErrorExt(r->tif_clientdata, module,
                 "Fractional scanlines cannot be read");
    return (0);
  }
  for (row = opacity; cc > 0 && len > 0; len -= scanline, row += scanline) {
    flush = *bp++, cc--;
    switch (flush) {
    case LITERALROW: /*
                      * The entire scanline is given as literal values.
                      */
      if (cc < scanline)
        goto bad;
      _TIFFmemcpy(row, bp, scanline);
      bp += scanline;
      cc -= scanline;
      break;
    case LITERALSPAN: {
      tmsize_t try0; /*
                      * The scanline has a literal span that begins at some
                      * offset.
                      */
      if (cc < 4)
        goto bad;
      try0 = (bp[0] * 256) + bp[1];
      flush = (bp[2] * 256) + bp[3];
      if (cc < 4 + flush || try0 + flush > scanline)
        goto bad;
      _TIFFmemcpy(row + try0, bp + 4, flush);
      bp += 4 + flush;
      cc -= 4 + flush;
      break;
    }
    default: {
      uint32 npixels = 0, prcvind;
      uint32 s_len = r->tif_dir.td_imagewidth;
      if (isTiled(r))
        s_len = r->tif_dir
                    .rest; /*
                            * The scanline is composed of a sequence of constant
                            * color ``runs''.  We shift into ``run mode'' and
                            * interpret bytes as codes of the form
                            * <color><npixels> until we've filled the scanline.
                            */
      op = row;
      for (;;) {
        prcvind = (uint32)((flush >> 6) & 0x3);
        flush &= 0x3f; /*
                        * Ensure the run does not exceed the scanline
                        * bounds, potentially resulting in a security
                        * issue.
                        */
        while (flush-- > 0 && npixels < s_len)
          SETPIXEL(op, prcvind);
        if (npixels >= s_len)
          break;
        if (cc == 0)
          goto bad;
        flush = *bp++, cc--;
      }
      break;
    }
    }
  }
  r->tif_rawcp = (uint8 *)bp;
  r->tif_rawcc = cc;
  return (1);
bad:
  TIFFErrorExt(r->tif_clientdata, module, "Not enough data for scanline %ld",
               (long)r->tif_row);
  return (0);
}