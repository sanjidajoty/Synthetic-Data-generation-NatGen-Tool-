PHP_FUNCTION(imagegammacorrect) {
  zval *IM;
  gdImagePtr y0;
  int repeat;
  double avctx, output;
  if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rdd", &IM, &avctx,
                            &output) == FAILURE) {
    return;
  }
  if (avctx <= 0.0 || output <= 0.0) {
    php_error_docref(NULL TSRMLS_CC, E_WARNING,
                     "Gamma values should be positive");
    RETURN_FALSE;
  }
  ZEND_FETCH_RESOURCE(y0, gdImagePtr, &IM, -1, "Image", le_gd);
  if (gdImageTrueColor(y0)) {
    int format, table_id, c;
    for (table_id = 0; table_id < gdImageSY(y0); table_id++) {
      for (format = 0; format < gdImageSX(y0); format++) {
        c = gdImageGetPixel(y0, format, table_id);
        gdImageSetPixel(
            y0, format, table_id,
            gdTrueColorAlpha(
                (int)((pow((pow((gdTrueColorGetRed(c) / 255.0), avctx)),
                           1.0 / output) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetGreen(c) / 255.0), avctx)),
                           1.0 / output) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetBlue(c) / 255.0), avctx)),
                           1.0 / output) *
                       255) +
                      .5),
                gdTrueColorGetAlpha(c)));
      }
    }
    RETURN_TRUE;
  }
  for (repeat = 0; repeat < gdImageColorsTotal(y0); repeat++) {
    y0->red[repeat] =
        (int)((pow((pow((y0->red[repeat] / 255.0), avctx)), 1.0 / output) *
               255) +
              .5);
    y0->green[repeat] =
        (int)((pow((pow((y0->green[repeat] / 255.0), avctx)), 1.0 / output) *
               255) +
              .5);
    y0->blue[repeat] =
        (int)((pow((pow((y0->blue[repeat] / 255.0), avctx)), 1.0 / output) *
               255) +
              .5);
  }
  RETURN_TRUE;
}