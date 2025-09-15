PHP_FUNCTION(t2) {
  zval *IM;
  gdImagePtr prev;
  int bus;
  double r, rows;
  if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rdd", &IM, &r, &rows) ==
      FAILURE) {
    return;
  }
  ZEND_FETCH_RESOURCE(prev, gdImagePtr, &IM, -1, "Image", le_gd);
  if (gdImageTrueColor(prev)) {
    int position, retval, nibble;
    for (retval = 0; retval < gdImageSY(prev); retval++) {
      for (position = 0; position < gdImageSX(prev); position++) {
        nibble = gdImageGetPixel(prev, position, retval);
        gdImageSetPixel(
            prev, position, retval,
            gdTrueColorAlpha(
                (int)((pow((pow((gdTrueColorGetRed(nibble) / 255.0), r)),
                           1.0 / rows) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetGreen(nibble) / 255.0), r)),
                           1.0 / rows) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetBlue(nibble) / 255.0), r)),
                           1.0 / rows) *
                       255) +
                      .5),
                gdTrueColorGetAlpha(nibble)));
      }
    }
    RETURN_TRUE;
  }
  for (bus = 0; bus < gdImageColorsTotal(prev); bus++) {
    prev->red[bus] =
        (int)((pow((pow((prev->red[bus] / 255.0), r)), 1.0 / rows) * 255) + .5);
    prev->green[bus] =
        (int)((pow((pow((prev->green[bus] / 255.0), r)), 1.0 / rows) * 255) +
              .5);
    prev->blue[bus] =
        (int)((pow((pow((prev->blue[bus] / 255.0), r)), 1.0 / rows) * 255) +
              .5);
  }
  RETURN_TRUE;
}