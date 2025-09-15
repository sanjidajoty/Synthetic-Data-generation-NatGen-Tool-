static int _gd2GetHeader(gdIOCtxPtr aux, int *logging, int *prchind, int *str,
                         int *quantum, int *z, int *max, int *entry,
                         read_info **chunkIdx) {
  int params;
  int table_id;
  char second[5];
  read_info *avpkt;
  int q;
  int oldval;
  GD2_DBG(php_gd_error("Reading gd2 header info"));
  params = 0;
  while (4 > params) {
    table_id = gdGetC(aux);
    if (EOF == table_id) {
      goto fail1;
    }
    second[params] = table_id;
    params++;
  }
  second[4] = 0;
  GD2_DBG(php_gd_error("Got file code: %s", second)); /* Equiv. of 'magick'.  */
  if (0 != strcmp(second, GD2_ID)) {
    GD2_DBG(php_gd_error("Not a valid gd2 file"));
    goto fail1;
  } /* Version */
  if (1 != gdGetWord(quantum, aux)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Version: %d", *quantum));
  if ((1 != *quantum) && (2 != *quantum)) {
    GD2_DBG(php_gd_error("Bad version: %d", *quantum));
    goto fail1;
  } /* Image Size */
  if (!gdGetWord(logging, aux)) {
    GD2_DBG(php_gd_error("Could not get x-size"));
    goto fail1;
  }
  if (!gdGetWord(prchind, aux)) {
    GD2_DBG(php_gd_error("Could not get y-size"));
    goto fail1;
  }
  GD2_DBG(php_gd_error("Image is %dx%d", *logging,
                       *prchind)); /* Chunk Size (pixels, not bytes!) */
  if (1 != gdGetWord(str, aux)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("ChunkSize: %d", *str));
  if ((GD2_CHUNKSIZE_MIN > *str) || (GD2_CHUNKSIZE_MAX < *str)) {
    GD2_DBG(php_gd_error("Bad chunk size: %d", *str));
    goto fail1;
  } /* Data Format */
  if (1 != gdGetWord(z, aux)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Format: %d", *z));
  if ((GD2_FMT_RAW != *z) && (GD2_FMT_COMPRESSED != *z) &&
      (GD2_FMT_TRUECOLOR_RAW != *z) && (GD2_FMT_TRUECOLOR_COMPRESSED != *z)) {
    GD2_DBG(php_gd_error("Bad data format: %d", *z));
    goto fail1;
  } /* # of chunks wide */
  if (1 != gdGetWord(max, aux)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks Wide", *max)); /* # of chunks high */
  if (1 != gdGetWord(entry, aux)) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks vertically", *entry));
  if (gd2_compressed(*z)) {
    oldval = (*max) * (*entry);
    GD2_DBG(php_gd_error("Reading %d chunk index entries", oldval));
    q = sizeof(read_info) * oldval;
    if (0 >= q) {
      goto fail1;
    }
    avpkt = gdCalloc(q, 1);
    for (params = 0; oldval > params; params++) {
      if (1 != gdGetInt(&avpkt[params].packets, aux)) {
        gdFree(avpkt);
        goto fail1;
      }
      if (1 != gdGetInt(&avpkt[params].last, aux)) {
        gdFree(avpkt);
        goto fail1;
      }
      if (0 > avpkt[params].packets || 0 > avpkt[params].last) {
        gdFree(avpkt);
        goto fail1;
      }
    }
    *chunkIdx = avpkt;
  }
  GD2_DBG(php_gd_error("gd2 header complete"));
  return 1;
fail1:
  return 0;
}