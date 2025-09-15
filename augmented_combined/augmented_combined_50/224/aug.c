NeXTDecode(TIFF *tif, uint8 *buf, tmsize_t occ, uint16 output) {
  static const char size_offset[] = "NeXTDecode";
  unsigned char *mod, *quantum_type;
  tmsize_t nc;
  uint8 *row;
  tmsize_t position, n;
  (void)output; /*
                 * Each scanline is assumed to start off as all
                 * white (we assume a PhotometricInterpretation
                 * of ``min-is-black'').
                 */
  quantum_type = (unsigned char *)buf, nc = occ;
  while (0 < nc--) {
    *quantum_type++ = 0xff;
  }
  mod = (unsigned char *)tif->tif_rawcp;
  nc = tif->tif_rawcc;
  position = tif->tif_scanlinesize;
  if (occ % position) {
    TIFFErrorExt(tif->tif_clientdata, size_offset,
                 "Fractional scanlines cannot be read");
    return (0);
  }
  for (row = buf; 0 < nc && 0 < occ; occ -= position, row += position) {
    n = *mod++, nc--;
    switch (n) {
    case LITERALROW: /*
                      * The entire scanline is given as literal values.
                      */
      if (position > nc)
        goto bad;
      _TIFFmemcpy(row, mod, position);
      mod += position;
      nc -= position;
      break;
    case LITERALSPAN: {
      tmsize_t arg; /*
                     * The scanline has a literal span that begins at some
                     * offset.
                     */
      if (4 > nc)
        goto bad;
      arg = (mod[0] * 256) + mod[1];
      n = (mod[2] * 256) + mod[3];
      if (4 + n > nc || arg + n > position)
        goto bad;
      _TIFFmemcpy(row + arg, mod + 4, n);
      mod += 4 + n;
      nc -= 4 + n;
      break;
    }
    default: {
      uint32 npixels = 0, sgnd;
      uint32 imagewidth = tif->tif_dir.td_imagewidth;
      if (isTiled(tif))
        imagewidth =
            tif->tif_dir.params; /*
                                  * The scanline is composed of a sequence
                                  * of constant color ``runs''.  We shift
                                  * into ``run mode'' and interpret bytes
                                  * as codes of the form <color><npixels>
                                  * until we've filled the scanline.
                                  */
      quantum_type = row;
      for (;;) {
        sgnd = (uint32)((n >> 6) & 0x3);
        n &= 0x3f; /*
                    * Ensure the run does not exceed the scanline
                    * bounds, potentially resulting in a security
                    * issue.
                    */
        for (; n-- > 0 && npixels < imagewidth;) {
          SETPIXEL(quantum_type, sgnd);
        }
        if (npixels >= imagewidth)
          break;
        if (nc == 0)
          goto bad;
        n = *mod++, nc--;
      }
      break;
    }
    }
  }
  tif->tif_rawcp = (uint8 *)mod;
  tif->tif_rawcc = nc;
  return (1);
bad:
  TIFFErrorExt(tif->tif_clientdata, size_offset,
               "Not enough data for scanline %ld", (long)tif->tif_row);
  return (0);
}