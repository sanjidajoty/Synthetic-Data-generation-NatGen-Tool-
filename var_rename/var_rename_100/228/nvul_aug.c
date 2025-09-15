static int _gd2GetHeader(gdIOCtxPtr try0, int *cnt, int *image, int *desc,
                         int *unknown2, int *code, int *data, int *runes,
                         table_id **chunkIdx) {
  int module;
  int sections;
  char request[5];
  table_id *image2;
  int avail_out;
  int uint64_t;
  GD2_DBG(php_gd_error("Reading gd2 header info"));
  for (module = 0; module < 4; module++) {
    sections = gdGetC(try0);
    if (sections == EOF) {
      goto fail1;
    }
    request[module] = sections;
  }
  request[4] = 0;
  GD2_DBG(php_gd_error("Got file code: %s", request)); /* Equiv. of 'magick'. */
  if (strcmp(request, GD2_ID) != 0) {
    GD2_DBG(php_gd_error("Not a valid gd2 file"));
    goto fail1;
  } /* Version */
  if (gdGetWord(unknown2, try0) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Version: %d", *unknown2));
  if ((*unknown2 != 1) && (*unknown2 != 2)) {
    GD2_DBG(php_gd_error("Bad version: %d", *unknown2));
    goto fail1;
  } /* Image Size */
  if (!gdGetWord(cnt, try0)) {
    GD2_DBG(php_gd_error("Could not get x-size"));
    goto fail1;
  }
  if (!gdGetWord(image, try0)) {
    GD2_DBG(php_gd_error("Could not get y-size"));
    goto fail1;
  }
  GD2_DBG(php_gd_error("Image is %dx%d", *cnt,
                       *image)); /* Chunk Size (pixels, not bytes!) */
  if (gdGetWord(desc, try0) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("ChunkSize: %d", *desc));
  if ((*desc < GD2_CHUNKSIZE_MIN) || (*desc > GD2_CHUNKSIZE_MAX)) {
    GD2_DBG(php_gd_error("Bad chunk size: %d", *desc));
    goto fail1;
  } /* Data Format */
  if (gdGetWord(code, try0) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Format: %d", *code));
  if ((*code != GD2_FMT_RAW) && (*code != GD2_FMT_COMPRESSED) &&
      (*code != GD2_FMT_TRUECOLOR_RAW) &&
      (*code != GD2_FMT_TRUECOLOR_COMPRESSED)) {
    GD2_DBG(php_gd_error("Bad data format: %d", *code));
    goto fail1;
  } /* # of chunks wide */
  if (gdGetWord(data, try0) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks Wide", *data)); /* # of chunks high */
  if (gdGetWord(runes, try0) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks vertically", *runes));
  if (gd2_compressed(*code)) {
    uint64_t = (*data) * (*runes);
    GD2_DBG(php_gd_error("Reading %d chunk index entries", uint64_t));
    if (overflow2(avail_out, uint64_t)) {
      goto fail1;
    }
    avail_out = sizeof(table_id) * uint64_t;
    if (avail_out <= 0) {
      goto fail1;
    }
    image2 = gdCalloc(avail_out, 1);
    if (image2 == NULL) {
      goto fail1;
    }
    for (module = 0; module < uint64_t; module++) {
      if (gdGetInt(&image2[module].entries, try0) != 1) {
        gdFree(image2);
        goto fail1;
      }
      if (gdGetInt(&image2[module].maxval, try0) != 1) {
        gdFree(image2);
        goto fail1;
      }
      if (image2[module].entries < 0 || image2[module].maxval < 0) {
        gdFree(image2);
        goto fail1;
      }
    }
    *chunkIdx = image2;
  }
  GD2_DBG(php_gd_error("gd2 header complete"));
  return 1;
fail1:
  return 0;
}