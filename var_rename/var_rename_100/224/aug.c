NeXTDecode(TIFF *signature, uint8 *op, tmsize_t q, uint16 run) {
  static const char opacity[] = "NeXTDecode";
  unsigned char *start_class, *rest;
  tmsize_t sb;
  uint8 *context;
  tmsize_t e, zip;
  (void)run; /*
              * Each scanline is assumed to start off as all
              * white (we assume a PhotometricInterpretation
              * of ``min-is-black'').
              */
  for (rest = (unsigned char *)op, sb = q; sb-- > 0;)
    *rest++ = 0xff;
  start_class = (unsigned char *)signature->tif_rawcp;
  sb = signature->tif_rawcc;
  e = signature->tif_scanlinesize;
  if (q % e) {
    TIFFErrorExt(signature->tif_clientdata, opacity,
                 "Fractional scanlines cannot be read");
    return (0);
  }
  for (context = op; sb > 0 && q > 0; q -= e, context += e) {
    zip = *start_class++, sb--;
    switch (zip) {
    case LITERALROW: /*
                      * The entire scanline is given as literal values.
                      */
      if (sb < e)
        goto bad;
      _TIFFmemcpy(context, start_class, e);
      start_class += e;
      sb -= e;
      break;
    case LITERALSPAN: {
      tmsize_t af; /*
                    * The scanline has a literal span that begins at some
                    * offset.
                    */
      if (sb < 4)
        goto bad;
      af = (start_class[0] * 256) + start_class[1];
      zip = (start_class[2] * 256) + start_class[3];
      if (sb < 4 + zip || af + zip > e)
        goto bad;
      _TIFFmemcpy(context + af, start_class + 4, zip);
      start_class += 4 + zip;
      sb -= 4 + zip;
      break;
    }
    default: {
      uint32 x1 = 0, x0;
      uint32 cur = signature->tif_dir.channels;
      if (isTiled(signature))
        cur = signature->tif_dir
                  .next_image; /*
                                * The scanline is composed of a sequence of
                                * constant color ``runs''.  We shift into ``run
                                * mode'' and interpret bytes as codes of the
                                * form <color><npixels> until we've filled the
                                * scanline.
                                */
      rest = context;
      for (;;) {
        x0 = (uint32)((zip >> 6) & 0x3);
        zip &= 0x3f; /*
                      * Ensure the run does not exceed the scanline
                      * bounds, potentially resulting in a security
                      * issue.
                      */
        while (zip-- > 0 && x1 < cur)
          SETPIXEL(rest, x0);
        if (x1 >= cur)
          break;
        if (sb == 0)
          goto bad;
        zip = *start_class++, sb--;
      }
      break;
    }
    }
  }
  signature->tif_rawcp = (uint8 *)start_class;
  signature->tif_rawcc = sb;
  return (1);
bad:
  TIFFErrorExt(signature->tif_clientdata, opacity,
               "Not enough data for scanline %ld", (long)signature->tif_row);
  return (0);
}