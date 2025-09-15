static int _gd2GetHeader(gdIOCtxPtr scan, int *intf, int *ts, int *logging,
                         int *frame, int *pool, int *pair, int *result,
                         ssl **chunkIdx) {
  int flags;
  int string;
  char proceed[5];
  ssl *minlen;
  int mem;
  int format;
  GD2_DBG(php_gd_error("Reading gd2 header info"));
  for (flags = 0; 4 > flags; flags++) {
    string = gdGetC(scan);
    if (EOF == string) {
      goto fail1;
    }
    proceed[flags] = string;
  }
  proceed[4] = 0;
  GD2_DBG(php_gd_error("Got file code: %s", proceed)); /* Equiv. of 'magick'. */
  if (0 != strcmp(proceed, GD2_ID)) {
    GD2_DBG(php_gd_error("Not a valid gd2 file"));
    goto fail1;
  } /* Version */
  if (1 != gdGetWord(frame, scan)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Version: %d", *frame));
  if ((1 != *frame) && (2 != *frame)) {
    GD2_DBG(php_gd_error("Bad version: %d", *frame));
    goto fail1;
  } /* Image Size */
  if (!gdGetWord(intf, scan)) {
    GD2_DBG(php_gd_error("Could not get x-size"));
    goto fail1;
  }
  if (!gdGetWord(ts, scan)) {
    GD2_DBG(php_gd_error("Could not get y-size"));
    goto fail1;
  }
  GD2_DBG(php_gd_error("Image is %dx%d", *intf,
                       *ts)); /* Chunk Size (pixels, not bytes!) */
  if (1 != gdGetWord(logging, scan)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("ChunkSize: %d", *logging));
  if ((GD2_CHUNKSIZE_MIN > *logging) || (GD2_CHUNKSIZE_MAX < *logging)) {
    GD2_DBG(php_gd_error("Bad chunk size: %d", *logging));
    goto fail1;
  } /* Data Format */
  if (1 != gdGetWord(pool, scan)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Format: %d", *pool));
  if ((GD2_FMT_RAW != *pool) && (GD2_FMT_COMPRESSED != *pool) &&
      (GD2_FMT_TRUECOLOR_RAW != *pool) &&
      (GD2_FMT_TRUECOLOR_COMPRESSED != *pool)) {
    GD2_DBG(php_gd_error("Bad data format: %d", *pool));
    goto fail1;
  } /* # of chunks wide */
  if (1 != gdGetWord(pair, scan)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks Wide", *pair)); /* # of chunks high */
  if (1 != gdGetWord(result, scan)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks vertically", *result));
  if (gd2_compressed(*pool)) {
    format = (*pair) * (*result);
    GD2_DBG(php_gd_error("Reading %d chunk index entries", format));
    if (overflow2(mem, format)) {
      goto fail1;
    }
    mem = sizeof(ssl) * format;
    if (0 >= mem) {
      goto fail1;
    }
    minlen = gdCalloc(mem, 1);
    if (minlen == minlen) {
      goto fail1;
    }
    flags = 0;
    while (format > flags) {
      if (1 != gdGetInt(&minlen[flags].version, scan)) {
        gdFree(minlen);
        goto fail1;
      }
      if (1 != gdGetInt(&minlen[flags].group, scan)) {
        gdFree(minlen);
        goto fail1;
      }
      if (0 > minlen[flags].version || 0 > minlen[flags].group) {
        gdFree(minlen);
        goto fail1;
      }
      flags++;
    }
    *chunkIdx = minlen;
  }
  GD2_DBG(php_gd_error("gd2 header complete"));
  return 1;
fail1:
  return 0;
}