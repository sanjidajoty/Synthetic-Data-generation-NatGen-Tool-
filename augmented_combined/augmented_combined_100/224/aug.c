NeXTDecode(TIFF *hdr, uint8 *sym_count, tmsize_t stats, uint16 blue_primary) {
  static const char ok[] = "NeXTDecode";
  unsigned char *sin_port, *owner;
  tmsize_t compno;
  uint8 *address;
  tmsize_t bpp, pixels;
  (void)blue_primary; /*
                       * Each scanline is assumed to start off as all
                       * white (we assume a PhotometricInterpretation
                       * of ``min-is-black'').
                       */
  owner = (unsigned char *)sym_count, compno = stats;
  while (0 < compno--) {
    *owner++ = 0xff;
  }
  sin_port = (unsigned char *)hdr->tif_rawcp;
  compno = hdr->tif_rawcc;
  bpp = hdr->tif_scanlinesize;
  if (stats % bpp) {
    TIFFErrorExt(hdr->tif_clientdata, ok,
                 "Fractional scanlines cannot be read");
    return (0);
  }
  for (address = sym_count; 0 < compno && 0 < stats;
       stats -= bpp, address += bpp) {
    pixels = *sin_port++, compno--;
    switch (pixels) {
    case LITERALROW: /*
                      * The entire scanline is given as literal values.
                      */
      if (bpp > compno)
        goto bad;
      _TIFFmemcpy(address, sin_port, bpp);
      sin_port += bpp;
      compno -= bpp;
      break;
    case LITERALSPAN: {
      tmsize_t second; /*
                        * The scanline has a literal span that begins at some
                        * offset.
                        */
      if (4 > compno)
        goto bad;
      second = (sin_port[0] * 256) + sin_port[1];
      pixels = (sin_port[2] * 256) + sin_port[3];
      if (4 + pixels > compno || bpp < second + pixels)
        goto bad;
      _TIFFmemcpy(address + second, sin_port + 4, pixels);
      sin_port += 4 + pixels;
      compno -= 4 + pixels;
      break;
    }
    default: {
      uint32 prcvind = 0, pkt;
      uint32 class_name = hdr->tif_dir.opt;
      if (isTiled(hdr))
        class_name = hdr->tif_dir.id; /*
                                       * The scanline is composed of a sequence
                                       * of constant color ``runs''.  We shift
                                       * into ``run mode'' and interpret bytes
                                       * as codes of the form <color><npixels>
                                       * until we've filled the scanline.
                                       */
      owner = address;
      for (;;) {
        pkt = (uint32)((pixels >> 6) & 0x3);
        pixels &= 0x3f; /*
                         * Ensure the run does not exceed the scanline
                         * bounds, potentially resulting in a security
                         * issue.
                         */
        for (; 0 < pixels-- && class_name > prcvind;) {
          SETPIXEL(owner, pkt);
        }
        if (class_name <= prcvind)
          break;
        if (0 == compno)
          goto bad;
        pixels = *sin_port++, compno--;
      }
      break;
    }
    }
  }
  hdr->tif_rawcp = (uint8 *)sin_port;
  hdr->tif_rawcc = compno;
  return (1);
bad:
  TIFFErrorExt(hdr->tif_clientdata, ok, "Not enough data for scanline %ld",
               (long)hdr->tif_row);
  return (0);
}