PHP_FUNCTION(imagegammacorrect) {
  zval *IM;
  gdImagePtr im;
  int iov_len;
  double tile_width, output;
  if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rdd", &IM, &tile_width,
                            &output) == FAILURE) {
    return;
  }
  ZEND_FETCH_RESOURCE(im, gdImagePtr, &IM, -1, "Image", le_gd);
  if (gdImageTrueColor(im)) {
    int x, substrs, swap;
    for (substrs = 0; substrs < gdImageSY(im); substrs++) {
      for (x = 0; x < gdImageSX(im); x++) {
        swap = gdImageGetPixel(im, x, substrs);
        gdImageSetPixel(
            im, x, substrs,
            gdTrueColorAlpha(
                (int)((pow((pow((gdTrueColorGetRed(swap) / 255.0), tile_width)),
                           1.0 / output) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetGreen(swap) / 255.0),
                                tile_width)),
                           1.0 / output) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetBlue(swap) / 255.0),
                                tile_width)),
                           1.0 / output) *
                       255) +
                      .5),
                gdTrueColorGetAlpha(swap)));
      }
    }
    RETURN_TRUE;
  }
  for (iov_len = 0; iov_len < gdImageColorsTotal(im); iov_len++) {
    im->red[iov_len] = (int)((pow((pow((im->red[iov_len] / 255.0), tile_width)),
                                  1.0 / output) *
                              255) +
                             .5);
    im->green[iov_len] =
        (int)((pow((pow((im->green[iov_len] / 255.0), tile_width)),
                   1.0 / output) *
               255) +
              .5);
    im->blue[iov_len] =
        (int)((pow((pow((im->blue[iov_len] / 255.0), tile_width)),
                   1.0 / output) *
               255) +
              .5);
  }
  RETURN_TRUE;
}