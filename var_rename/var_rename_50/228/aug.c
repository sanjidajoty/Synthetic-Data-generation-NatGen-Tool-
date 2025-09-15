static int _gd2GetHeader(gdIOCtxPtr iov_len, int *pb, int *sy,
                         int *number_colors, int *j, int *fmt, int *ncx,
                         int *palette, t_chunk_info **chunkIdx) {
  int obj;
  int ch;
  char id[5];
  t_chunk_info *sb;
  int sidx;
  int nc;
  GD2_DBG(php_gd_error("Reading gd2 header info"));
  for (obj = 0; obj < 4; obj++) {
    ch = gdGetC(iov_len);
    if (ch == EOF) {
      goto fail1;
    }
    id[obj] = ch;
  }
  id[4] = 0;
  GD2_DBG(php_gd_error("Got file code: %s", id)); /* Equiv. of 'magick'.  */
  if (strcmp(id, GD2_ID) != 0) {
    GD2_DBG(php_gd_error("Not a valid gd2 file"));
    goto fail1;
  } /* Version */
  if (gdGetWord(j, iov_len) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Version: %d", *j));
  if ((*j != 1) && (*j != 2)) {
    GD2_DBG(php_gd_error("Bad version: %d", *j));
    goto fail1;
  } /* Image Size */
  if (!gdGetWord(pb, iov_len)) {
    GD2_DBG(php_gd_error("Could not get x-size"));
    goto fail1;
  }
  if (!gdGetWord(sy, iov_len)) {
    GD2_DBG(php_gd_error("Could not get y-size"));
    goto fail1;
  }
  GD2_DBG(php_gd_error("Image is %dx%d", *pb,
                       *sy)); /* Chunk Size (pixels, not bytes!) */
  if (gdGetWord(number_colors, iov_len) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("ChunkSize: %d", *number_colors));
  if ((*number_colors < GD2_CHUNKSIZE_MIN) ||
      (*number_colors > GD2_CHUNKSIZE_MAX)) {
    GD2_DBG(php_gd_error("Bad chunk size: %d", *number_colors));
    goto fail1;
  } /* Data Format */
  if (gdGetWord(fmt, iov_len) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("Format: %d", *fmt));
  if ((*fmt != GD2_FMT_RAW) && (*fmt != GD2_FMT_COMPRESSED) &&
      (*fmt != GD2_FMT_TRUECOLOR_RAW) &&
      (*fmt != GD2_FMT_TRUECOLOR_COMPRESSED)) {
    GD2_DBG(php_gd_error("Bad data format: %d", *fmt));
    goto fail1;
  } /* # of chunks wide */
  if (gdGetWord(ncx, iov_len) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks Wide", *ncx)); /* # of chunks high */
  if (gdGetWord(palette, iov_len) != 1) {
    goto fail1;
  }
  GD2_DBG(php_gd_error("%d Chunks vertically", *palette));
  if (gd2_compressed(*fmt)) {
    nc = (*ncx) * (*palette);
    GD2_DBG(php_gd_error("Reading %d chunk index entries", nc));
    sidx = sizeof(t_chunk_info) * nc;
    if (sidx <= 0) {
      goto fail1;
    }
    sb = gdCalloc(sidx, 1);
    for (obj = 0; obj < nc; obj++) {
      if (gdGetInt(&sb[obj].row, iov_len) != 1) {
        gdFree(sb);
        goto fail1;
      }
      if (gdGetInt(&sb[obj].sections, iov_len) != 1) {
        gdFree(sb);
        goto fail1;
      }
      if (sb[obj].row < 0 || sb[obj].sections < 0) {
        gdFree(sb);
        goto fail1;
      }
    }
    *chunkIdx = sb;
  }
  GD2_DBG(php_gd_error("gd2 header complete"));
  return 1;
fail1:
  return 0;
}