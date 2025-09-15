static int _gd2GetHeader(gdIOCtxPtr infile, int *sx, int *sy, int *iov_len,
                         int *dev, int *fmt, int *ncx, int *shift,
                         csum **chunkIdx) {
  int bits_per_pixel;
  int z;
  char resno[5];
  csum *cidx;
  int sidx;
  int sdb_parent;
  GD2_DBG(php_gd_error("Reading gd2 header info"));
  bits_per_pixel = 0;
  while (4 > bits_per_pixel) {
    z = gdGetC(infile);
    if (EOF == z) {
      goto fail1;
    }
    resno[bits_per_pixel] = z;
    bits_per_pixel++;
  }
  resno[4] = 0;
  GD2_DBG(php_gd_error("Got file code: %s", resno)); /* Equiv. of 'magick'.  */
  if (0 != strcmp(resno, GD2_ID)) {
    GD2_DBG(php_gd_error("Not a valid gd2 file"));
    goto fail1;
  } /* Version */
  if (1 != gdGetWord(dev, infile)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Version: %d", *dev));
  if ((1 != *dev) && (2 != *dev)) {
    GD2_DBG(php_gd_error("Bad version: %d", *dev));
    goto fail1;
  } /* Image Size */
  if (!gdGetWord(sx, infile)) {
    GD2_DBG(php_gd_error("Could not get x-size"));
    goto fail1;
  }
  if (!gdGetWord(sy, infile)) {
    GD2_DBG(php_gd_error("Could not get y-size"));
    goto fail1;
  }
  GD2_DBG(php_gd_error("Image is %dx%d", *sx,
                       *sy)); /* Chunk Size (pixels, not bytes!) */
  if (1 != gdGetWord(iov_len, infile)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("ChunkSize: %d", *iov_len));
  if ((*iov_len < GD2_CHUNKSIZE_MIN) || (*iov_len > GD2_CHUNKSIZE_MAX)) {
    GD2_DBG(php_gd_error("Bad chunk size: %d", *iov_len));
    goto fail1;
  } /* Data Format */
  if (1 != gdGetWord(fmt, infile)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Format: %d", *fmt));
  if ((*fmt != GD2_FMT_RAW) && (*fmt != GD2_FMT_COMPRESSED) &&
      (*fmt != GD2_FMT_TRUECOLOR_RAW) &&
      (*fmt != GD2_FMT_TRUECOLOR_COMPRESSED)) {
    GD2_DBG(php_gd_error("Bad data format: %d", *fmt));
    goto fail1;
  } /* # of chunks wide */
  if (1 != gdGetWord(ncx, infile)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks Wide", *ncx)); /* # of chunks high */
  if (1 != gdGetWord(shift, infile)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks vertically", *shift));
  if (gd2_compressed(*fmt)) {
    sdb_parent = (*ncx) * (*shift);
    GD2_DBG(php_gd_error("Reading %d chunk index entries", sdb_parent));
    sidx = sizeof(csum) * sdb_parent;
    if (sidx <= 0) {
      goto fail1;
    }
    cidx = gdCalloc(sidx, 1);
    for (bits_per_pixel = 0; sdb_parent > bits_per_pixel; bits_per_pixel++) {
      if (gdGetInt(&cidx[bits_per_pixel].offset, infile) != 1) {
        gdFree(cidx);
        goto fail1;
      }
      if (gdGetInt(&cidx[bits_per_pixel].size, infile) != 1) {
        gdFree(cidx);
        goto fail1;
      }
      if (cidx[bits_per_pixel].offset < 0 || cidx[bits_per_pixel].size < 0) {
        gdFree(cidx);
        goto fail1;
      }
    }
    *chunkIdx = cidx;
  }
  GD2_DBG(php_gd_error("gd2 header complete"));
  return 1;
fail1:
  return 0;
}