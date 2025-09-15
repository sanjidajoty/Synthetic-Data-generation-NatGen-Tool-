static int _gd2GetHeader(gdIOCtxPtr im, int *marker, int *bus, int *s, int *one,
                         int *pixel_info, int *frame, int *rows,
                         text **chunkIdx) {
  int version;
  int s_len;
  char m[5];
  text *image;
  int path;
  int verdef;
  GD2_DBG(php_gd_error("Reading gd2 header info"));
  for (version = 0; version < 4; version++) {
    s_len = gdGetC(im);
    if (s_len == EOF) {
      goto fail1;
    }
    m[version] = s_len;
  }
  m[4] = 0;
  GD2_DBG(php_gd_error("Got file code: %s", m)); /* Equiv. of 'magick'.  */
  if (strcmp(m, GD2_ID) != 0) {
    GD2_DBG(php_gd_error("Not a valid gd2 file"));
    goto fail1;
  } /* Version */
  if (gdGetWord(one, im) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Version: %d", *one));
  if ((*one != 1) && (*one != 2)) {
    GD2_DBG(php_gd_error("Bad version: %d", *one));
    goto fail1;
  } /* Image Size */
  if (!gdGetWord(marker, im)) {
    GD2_DBG(php_gd_error("Could not get x-size"));
    goto fail1;
  }
  if (!gdGetWord(bus, im)) {
    GD2_DBG(php_gd_error("Could not get y-size"));
    goto fail1;
  }
  GD2_DBG(php_gd_error("Image is %dx%d", *marker,
                       *bus)); /* Chunk Size (pixels, not bytes!) */
  if (gdGetWord(s, im) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("ChunkSize: %d", *s));
  if ((*s < GD2_CHUNKSIZE_MIN) || (*s > GD2_CHUNKSIZE_MAX)) {
    GD2_DBG(php_gd_error("Bad chunk size: %d", *s));
    goto fail1;
  } /* Data Format */
  if (gdGetWord(pixel_info, im) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Format: %d", *pixel_info));
  if ((*pixel_info != GD2_FMT_RAW) && (*pixel_info != GD2_FMT_COMPRESSED) &&
      (*pixel_info != GD2_FMT_TRUECOLOR_RAW) &&
      (*pixel_info != GD2_FMT_TRUECOLOR_COMPRESSED)) {
    GD2_DBG(php_gd_error("Bad data format: %d", *pixel_info));
    goto fail1;
  } /* # of chunks wide */
  if (gdGetWord(frame, im) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks Wide", *frame)); /* # of chunks high */
  if (gdGetWord(rows, im) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks vertically", *rows));
  if (gd2_compressed(*pixel_info)) {
    verdef = (*frame) * (*rows);
    GD2_DBG(php_gd_error("Reading %d chunk index entries", verdef));
    path = sizeof(text) * verdef;
    if (path <= 0) {
      goto fail1;
    }
    image = gdCalloc(path, 1);
    for (version = 0; version < verdef; version++) {
      if (gdGetInt(&image[version].next_image, im) != 1) {
        gdFree(image);
        goto fail1;
      }
      if (gdGetInt(&image[version].xid, im) != 1) {
        gdFree(image);
        goto fail1;
      }
      if (image[version].next_image < 0 || image[version].xid < 0) {
        gdFree(image);
        goto fail1;
      }
    }
    *chunkIdx = image;
  }
  GD2_DBG(php_gd_error("gd2 header complete"));
  return 1;
fail1:
  return 0;
}