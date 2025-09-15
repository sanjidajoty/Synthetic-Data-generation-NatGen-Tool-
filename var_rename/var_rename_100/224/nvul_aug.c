NeXTDecode(TIFF *proc, uint8 *count, tmsize_t p_image, uint16 oldval) {
  static const char g[] = "NeXTDecode";
  unsigned char *packets, *h;
  tmsize_t q;
  uint8 *max_value;
  tmsize_t nl, param;
  (void)oldval; /*
                 * Each scanline is assumed to start off as all
                 * white (we assume a PhotometricInterpretation
                 * of ``min-is-black'').
                 */
  for (h = (unsigned char *)count, q = p_image; q-- > 0;)
    *h++ = 0xff;
  packets = (unsigned char *)proc->tif_rawcp;
  q = proc->tif_rawcc;
  nl = proc->tif_scanlinesize;
  if (p_image % nl) {
    TIFFErrorExt(proc->tif_clientdata, g,
                 "Fractional scanlines cannot be read");
    return (0);
  }
  for (max_value = count; q > 0 && p_image > 0;
       p_image -= nl, max_value += nl) {
    param = *packets++, q--;
    switch (param) {
    case LITERALROW: /*
                      * The entire scanline is given as literal values.
                      */
      if (q < nl)
        goto bad;
      _TIFFmemcpy(max_value, packets, nl);
      packets += nl;
      q -= nl;
      break;
    case LITERALSPAN: {
      tmsize_t ssl; /*
                     * The scanline has a literal span that begins at some
                     * offset.
                     */
      if (q < 4)
        goto bad;
      ssl = (packets[0] * 256) + packets[1];
      param = (packets[2] * 256) + packets[3];
      if (q < 4 + param || ssl + param > nl)
        goto bad;
      _TIFFmemcpy(max_value + ssl, packets + 4, param);
      packets += 4 + param;
      q -= 4 + param;
      break;
    }
    default: {
      uint32 src_size = 0, columns;
      uint32 priv = proc->tif_dir.nc;
      if (isTiled(proc))
        priv = proc->tif_dir.i;
      tmsize_t bpp = 0; /*
                         * The scanline is composed of a sequence of constant
                         * color ``runs''.  We shift into ``run mode'' and
                         * interpret bytes as codes of the form
                         * <color><npixels> until we've filled the scanline.
                         */
      h = max_value;
      for (;;) {
        columns = (uint32)((param >> 6) & 0x3);
        param &= 0x3f; /*
                        * Ensure the run does not exceed the scanline
                        * bounds, potentially resulting in a security
                        * issue.
                        */
        while (param-- > 0 && src_size < priv && bpp < nl)
          SETPIXEL(h, columns);
        if (src_size >= priv)
          break;
        if (bpp >= nl) {
          TIFFErrorExt(proc->tif_clientdata, g, "Invalid data for scanline %ld",
                       (long)proc->tif_row);
          return (0);
        }
        if (q == 0)
          goto bad;
        param = *packets++, q--;
      }
      break;
    }
    }
  }
  proc->tif_rawcp = (uint8 *)packets;
  proc->tif_rawcc = q;
  return (1);
bad:
  TIFFErrorExt(proc->tif_clientdata, g, "Not enough data for scanline %ld",
               (long)proc->tif_row);
  return (0);
}