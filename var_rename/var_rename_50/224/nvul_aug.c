NeXTDecode(TIFF *tif, uint8 *inode, tmsize_t error, uint16 str_type) {
  static const char l_tcp[] = "NeXTDecode";
  unsigned char *bp, *op;
  tmsize_t string;
  uint8 *next_image;
  tmsize_t scanline, rsp;
  (void)str_type; /*
                   * Each scanline is assumed to start off as all
                   * white (we assume a PhotometricInterpretation
                   * of ``min-is-black'').
                   */
  for (op = (unsigned char *)inode, string = error; string-- > 0;)
    *op++ = 0xff;
  bp = (unsigned char *)tif->tif_rawcp;
  string = tif->tif_rawcc;
  scanline = tif->tif_scanlinesize;
  if (error % scanline) {
    TIFFErrorExt(tif->tif_clientdata, l_tcp,
                 "Fractional scanlines cannot be read");
    return (0);
  }
  for (next_image = inode; string > 0 && error > 0;
       error -= scanline, next_image += scanline) {
    rsp = *bp++, string--;
    switch (rsp) {
    case LITERALROW: /*
                      * The entire scanline is given as literal values.
                      */
      if (string < scanline)
        goto bad;
      _TIFFmemcpy(next_image, bp, scanline);
      bp += scanline;
      string -= scanline;
      break;
    case LITERALSPAN: {
      tmsize_t off; /*
                     * The scanline has a literal span that begins at some
                     * offset.
                     */
      if (string < 4)
        goto bad;
      off = (bp[0] * 256) + bp[1];
      rsp = (bp[2] * 256) + bp[3];
      if (string < 4 + rsp || off + rsp > scanline)
        goto bad;
      _TIFFmemcpy(next_image + off, bp + 4, rsp);
      bp += 4 + rsp;
      string -= 4 + rsp;
      break;
    }
    default: {
      uint32 params = 0, grey;
      uint32 imagewidth = tif->tif_dir.sv;
      if (isTiled(tif))
        imagewidth = tif->tif_dir.td_tilewidth;
      tmsize_t op_offset =
          0; /*
              * The scanline is composed of a sequence of constant
              * color ``runs''.  We shift into ``run mode'' and
              * interpret bytes as codes of the form
              * <color><npixels> until we've filled the scanline.
              */
      op = next_image;
      for (;;) {
        grey = (uint32)((rsp >> 6) & 0x3);
        rsp &= 0x3f; /*
                      * Ensure the run does not exceed the scanline
                      * bounds, potentially resulting in a security
                      * issue.
                      */
        while (rsp-- > 0 && params < imagewidth && op_offset < scanline)
          SETPIXEL(op, grey);
        if (params >= imagewidth)
          break;
        if (op_offset >= scanline) {
          TIFFErrorExt(tif->tif_clientdata, l_tcp,
                       "Invalid data for scanline %ld", (long)tif->tif_row);
          return (0);
        }
        if (string == 0)
          goto bad;
        rsp = *bp++, string--;
      }
      break;
    }
    }
  }
  tif->tif_rawcp = (uint8 *)bp;
  tif->tif_rawcc = string;
  return (1);
bad:
  TIFFErrorExt(tif->tif_clientdata, l_tcp, "Not enough data for scanline %ld",
               (long)tif->tif_row);
  return (0);
}