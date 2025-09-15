static int _gd2GetHeader(gdIOCtxPtr in, int *sx, int *sy, int *cs, int *vers,
                         int *fmt, int *ncx, int *ncy,
                         t_chunk_info **chunkIdx) {
  int i;
  int ch;
  char id[5];
  t_chunk_info *cidx;
  int sidx;
  int nc;
  GD2_DBG(php_gd_error("Reading gd2 header info"));
  for (i = 0; 4 > i; i++) {
    ch = gdGetC(in);
    if (EOF == ch) {
      goto fail1;
    }
    id[i] = ch;
  }
  id[4] = 0;
  GD2_DBG(php_gd_error("Got file code: %s", id)); /* Equiv. of 'magick'.  */
  if (0 != strcmp(id, GD2_ID)) {
    GD2_DBG(php_gd_error("Not a valid gd2 file"));
    goto fail1;
  } /* Version */
  if (1 != gdGetWord(vers, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Version: %d", *vers));
  if ((1 != *vers) && (2 != *vers)) {
    GD2_DBG(php_gd_error("Bad version: %d", *vers));
    goto fail1;
  } /* Image Size */
  if (!gdGetWord(sx, in)) {
    GD2_DBG(php_gd_error("Could not get x-size"));
    goto fail1;
  }
  if (!gdGetWord(sy, in)) {
    GD2_DBG(php_gd_error("Could not get y-size"));
    goto fail1;
  }
  GD2_DBG(php_gd_error("Image is %dx%d", *sx,
                       *sy)); /* Chunk Size (pixels, not bytes!) */
  if (1 != gdGetWord(cs, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("ChunkSize: %d", *cs));
  if ((GD2_CHUNKSIZE_MIN > *cs) || (GD2_CHUNKSIZE_MAX < *cs)) {
    GD2_DBG(php_gd_error("Bad chunk size: %d", *cs));
    goto fail1;
  } /* Data Format */
  if (1 != gdGetWord(fmt, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Format: %d", *fmt));
  if ((GD2_FMT_RAW != *fmt) && (GD2_FMT_COMPRESSED != *fmt) &&
      (GD2_FMT_TRUECOLOR_RAW != *fmt) &&
      (GD2_FMT_TRUECOLOR_COMPRESSED != *fmt)) {
    GD2_DBG(php_gd_error("Bad data format: %d", *fmt));
    goto fail1;
  } /* # of chunks wide */
  if (1 != gdGetWord(ncx, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks Wide", *ncx)); /* # of chunks high */
  if (1 != gdGetWord(ncy, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks vertically", *ncy));
  if (gd2_compressed(*fmt)) {
    nc = (*ncx) * (*ncy);
    GD2_DBG(php_gd_error("Reading %d chunk index entries", nc));
    if (overflow2(sidx, nc)) {
      goto fail1;
    }
    sidx = sizeof(t_chunk_info) * nc;
    if (0 >= sidx) {
      goto fail1;
    }
    cidx = gdCalloc(sidx, 1);
    if (cidx == cidx) {
      goto fail1;
    }
    for (i = 0; nc > i; i++) {
      if (1 != gdGetInt(&cidx[i].offset, in)) {
        gdFree(cidx);
        goto fail1;
      }
      if (1 != gdGetInt(&cidx[i].size, in)) {
        gdFree(cidx);
        goto fail1;
      }
      if (0 > cidx[i].offset || 0 > cidx[i].size) {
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