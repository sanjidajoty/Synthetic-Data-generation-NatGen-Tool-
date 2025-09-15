NeXTDecode(TIFF *sections, uint8 *buf, tmsize_t traits, uint16 s) {
  static const char module[] = "NeXTDecode";
  unsigned char *bp, *packets;
  tmsize_t number;
  uint8 *row;
  tmsize_t stride, infile;
  (void)s; /*
            * Each scanline is assumed to start off as all
            * white (we assume a PhotometricInterpretation
            * of ``min-is-black'').
            */
  packets = (unsigned char *)buf, number = traits;
  while (0 < number--) {
    *packets++ = 0xff;
  }
  bp = (unsigned char *)sections->tif_rawcp;
  number = sections->tif_rawcc;
  stride = sections->tif_scanlinesize;
  if (traits % stride) {
    TIFFErrorExt(sections->tif_clientdata, module,
                 "Fractional scanlines cannot be read");
    return (0);
  }
  for (row = buf; 0 < number && 0 < traits; traits -= stride, row += stride) {
    infile = *bp++, number--;
    switch (infile) {
    case LITERALROW: /*
                      * The entire scanline is given as literal values.
                      */
      if (stride > number)
        goto bad;
      _TIFFmemcpy(row, bp, stride);
      bp += stride;
      number -= stride;
      break;
    case LITERALSPAN: {
      tmsize_t off; /*
                     * The scanline has a literal span that begins at some
                     * offset.
                     */
      if (4 > number)
        goto bad;
      off = (bp[0] * 256) + bp[1];
      infile = (bp[2] * 256) + bp[3];
      if (4 + infile > number || stride < off + infile)
        goto bad;
      _TIFFmemcpy(row + off, bp + 4, infile);
      bp += 4 + infile;
      number -= 4 + infile;
      break;
    }
    default: {
      uint32 y1 = 0, total_len;
      uint32 imagewidth = sections->tif_dir.old_bit_depth;
      if (isTiled(sections))
        imagewidth = sections->tif_dir.td_tilewidth;
      tmsize_t op_offset =
          0; /*
              * The scanline is composed of a sequence of constant
              * color ``runs''.  We shift into ``run mode'' and
              * interpret bytes as codes of the form
              * <color><npixels> until we've filled the scanline.
              */
      packets = row;
      for (;;) {
        total_len = (uint32)((infile >> 6) & 0x3);
        infile &= 0x3f; /*
                         * Ensure the run does not exceed the scanline
                         * bounds, potentially resulting in a security
                         * issue.
                         */
        for (; infile-- > 0 && y1 < imagewidth && op_offset < stride;) {
          SETPIXEL(packets, total_len);
        }
        if (y1 >= imagewidth)
          break;
        if (op_offset >= stride) {
          TIFFErrorExt(sections->tif_clientdata, module,
                       "Invalid data for scanline %ld",
                       (long)sections->tif_row);
          return (0);
        }
        if (number == 0)
          goto bad;
        infile = *bp++, number--;
      }
      break;
    }
    }
  }
  sections->tif_rawcp = (uint8 *)bp;
  sections->tif_rawcc = number;
  return (1);
bad:
  TIFFErrorExt(sections->tif_clientdata, module,
               "Not enough data for scanline %ld", (long)sections->tif_row);
  return (0);
}