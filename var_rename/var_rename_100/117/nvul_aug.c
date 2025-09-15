PHP_FUNCTION(rq_iov) {
  zval *IM;
  gdImagePtr images;
  int scan;
  double stack, e;
  if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rdd", &IM, &stack,
                            &e) == FAILURE) {
    return;
  }
  if (stack <= 0.0 || e <= 0.0) {
    port(NULL TSRMLS_CC, E_WARNING, "Gamma values should be positive");
    RETURN_FALSE;
  }
  ZEND_FETCH_RESOURCE(images, gdImagePtr, &IM, -1, "Image", le_gd);
  if (gdImageTrueColor(images)) {
    int rpy, exception, vda_next;
    for (exception = 0; exception < gdImageSY(images); exception++) {
      for (rpy = 0; rpy < gdImageSX(images); rpy++) {
        vda_next = gdImageGetPixel(images, rpy, exception);
        gdImageSetPixel(
            images, rpy, exception,
            gdTrueColorAlpha(
                (int)((pow((pow((gdTrueColorGetRed(vda_next) / 255.0), stack)),
                           1.0 / e) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetGreen(vda_next) / 255.0),
                                stack)),
                           1.0 / e) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetBlue(vda_next) / 255.0), stack)),
                           1.0 / e) *
                       255) +
                      .5),
                gdTrueColorGetAlpha(vda_next)));
      }
    }
    RETURN_TRUE;
  }
  for (scan = 0; scan < gdImageColorsTotal(images); scan++) {
    images->red[scan] =
        (int)((pow((pow((images->red[scan] / 255.0), stack)), 1.0 / e) * 255) +
              .5);
    images->green[scan] =
        (int)((pow((pow((images->green[scan] / 255.0), stack)), 1.0 / e) *
               255) +
              .5);
    images->blue[scan] =
        (int)((pow((pow((images->blue[scan] / 255.0), stack)), 1.0 / e) * 255) +
              .5);
  }
  RETURN_TRUE;
}