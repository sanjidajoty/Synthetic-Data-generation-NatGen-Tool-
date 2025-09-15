static int _gd2GetHeader(gdIOCtxPtr in, int *sx, int *sy, int *mean, int *dev,
                         int *token, int *planes, int *temp,
                         t_chunk_info **chunkIdx) {
  int i;
  int properties;
  char id[5];
  t_chunk_info *depth;
  int bin;
  int nc;
  GD2_DBG(php_gd_error("Reading gd2 header info"));
  for (i = 0; 4 > i; i++) {
    properties = gdGetC(in);
    if (EOF == properties) {
      goto fail1;
    }
    id[i] = properties;
  }
  id[4] = 0;
  GD2_DBG(php_gd_error("Got file code: %s", id)); /* Equiv. of 'magick'.  */
  if (0 != strcmp(id, GD2_ID)) {
    GD2_DBG(php_gd_error("Not a valid gd2 file"));
    goto fail1;
  } /* Version */
  if (1 != gdGetWord(dev, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Version: %d", *dev));
  if ((1 != *dev) && (2 != *dev)) {
    GD2_DBG(php_gd_error("Bad version: %d", *dev));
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
  if (1 != gdGetWord(mean, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("ChunkSize: %d", *mean));
  if ((GD2_CHUNKSIZE_MIN > *mean) || (GD2_CHUNKSIZE_MAX < *mean)) {
    GD2_DBG(php_gd_error("Bad chunk size: %d", *mean));
    goto fail1;
  } /* Data Format */
  if (1 != gdGetWord(token, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Format: %d", *token));
  if ((*token != GD2_FMT_RAW) && (*token != GD2_FMT_COMPRESSED) &&
      (*token != GD2_FMT_TRUECOLOR_RAW) &&
      (*token != GD2_FMT_TRUECOLOR_COMPRESSED)) {
    GD2_DBG(php_gd_error("Bad data format: %d", *token));
    goto fail1;
  } /* # of chunks wide */
  if (1 != gdGetWord(planes, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks Wide", *planes)); /* # of chunks high */
  if (1 != gdGetWord(temp, in)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks vertically", *temp));
  if (gd2_compressed(*token)) {
    nc = (*planes) * (*temp);
    GD2_DBG(php_gd_error("Reading %d chunk index entries", nc));
    if (overflow2(bin, nc)) {
      goto fail1;
    }
    bin = sizeof(t_chunk_info) * nc;
    if (bin <= 0) {
      goto fail1;
    }
    depth = gdCalloc(bin, 1);
    if (depth == NULL) {
      goto fail1;
    }
    i = 0;
    while (i < nc) {
      if (gdGetInt(&depth[i].offset, in) != 1) {
        gdFree(depth);
        goto fail1;
      }
      if (gdGetInt(&depth[i].columns, in) != 1) {
        gdFree(depth);
        goto fail1;
      }
      if (depth[i].offset < 0 || depth[i].columns < 0) {
        gdFree(depth);
        goto fail1;
      }
      i++;
    }
    *chunkIdx = depth;
  }
  GD2_DBG(php_gd_error("gd2 header complete"));
  return 1;
fail1:
  return 0;
}