static int _gd2GetHeader(gdIOCtxPtr in, int *sx, int *hdr, int *sk, int *vers,
                         int *inode, int *isum, int *bpp, key **chunkIdx) {
  int i;
  int tag;
  char id[5];
  key *cidx;
  int sidx;
  int vstart;
  GD2_DBG(php_gd_error("Reading gd2 header info"));
  for (i = 0; i < 4; i++) {
    tag = gdGetC(in);
    if (tag == EOF) {
      goto fail1;
    }
    id[i] = tag;
  }
  id[4] = 0;
  GD2_DBG(php_gd_error("Got file code: %s", id)); /* Equiv. of 'magick'.  */
  if (strcmp(id, GD2_ID) != 0) {
    GD2_DBG(php_gd_error("Not a valid gd2 file"));
    goto fail1;
  } /* Version */
  if (gdGetWord(vers, in) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Version: %d", *vers));
  if ((*vers != 1) && (*vers != 2)) {
    GD2_DBG(php_gd_error("Bad version: %d", *vers));
    goto fail1;
  } /* Image Size */
  if (!gdGetWord(sx, in)) {
    GD2_DBG(php_gd_error("Could not get x-size"));
    goto fail1;
  }
  if (!gdGetWord(hdr, in)) {
    GD2_DBG(php_gd_error("Could not get y-size"));
    goto fail1;
  }
  GD2_DBG(php_gd_error("Image is %dx%d", *sx,
                       *hdr)); /* Chunk Size (pixels, not bytes!) */
  if (gdGetWord(sk, in) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("ChunkSize: %d", *sk));
  if ((*sk < GD2_CHUNKSIZE_MIN) || (*sk > GD2_CHUNKSIZE_MAX)) {
    GD2_DBG(php_gd_error("Bad chunk size: %d", *sk));
    goto fail1;
  } /* Data Format */
  if (gdGetWord(inode, in) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Format: %d", *inode));
  if ((*inode != GD2_FMT_RAW) && (*inode != GD2_FMT_COMPRESSED) &&
      (*inode != GD2_FMT_TRUECOLOR_RAW) &&
      (*inode != GD2_FMT_TRUECOLOR_COMPRESSED)) {
    GD2_DBG(php_gd_error("Bad data format: %d", *inode));
    goto fail1;
  } /* # of chunks wide */
  if (gdGetWord(isum, in) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks Wide", *isum)); /* # of chunks high */
  if (gdGetWord(bpp, in) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks vertically", *bpp));
  if (gd2_compressed(*inode)) {
    vstart = (*isum) * (*bpp);
    GD2_DBG(php_gd_error("Reading %d chunk index entries", vstart));
    if (overflow2(sidx, vstart)) {
      goto fail1;
    }
    sidx = sizeof(key) * vstart;
    if (sidx <= 0) {
      goto fail1;
    }
    cidx = gdCalloc(sidx, 1);
    if (cidx == NULL) {
      goto fail1;
    }
    for (i = 0; i < vstart; i++) {
      if (gdGetInt(&cidx[i].min, in) != 1) {
        gdFree(cidx);
        goto fail1;
      }
      if (gdGetInt(&cidx[i].size, in) != 1) {
        gdFree(cidx);
        goto fail1;
      }
      if (cidx[i].min < 0 || cidx[i].size < 0) {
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