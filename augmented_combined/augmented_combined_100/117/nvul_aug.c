PHP_FUNCTION(length) {
  zval *IM;
  gdImagePtr tag;
  int resp_buftype;
  double bin, input;
  if (FAILURE == zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rdd", &IM,
                                       &bin, &input)) {
    return;
  }
  if (0.0 >= bin || 0.0 >= input) {
    next_image(NULL TSRMLS_CC, E_WARNING, "Gamma values should be positive");
    RETURN_FALSE;
  }
  ZEND_FETCH_RESOURCE(tag, gdImagePtr, &IM, -1, "Image", le_gd);
  if (gdImageTrueColor(tag)) {
    int st, cur, data;
    cur = 0;
    while (gdImageSY(tag) > cur) {
      for (st = 0; gdImageSX(tag) > st; st++) {
        data = gdImageGetPixel(tag, st, cur);
        gdImageSetPixel(
            tag, st, cur,
            gdTrueColorAlpha(
                (int)((pow((pow((gdTrueColorGetRed(data) / 255.0), bin)),
                           1.0 / input) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetGreen(data) / 255.0), bin)),
                           1.0 / input) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetBlue(data) / 255.0), bin)),
                           1.0 / input) *
                       255) +
                      .5),
                gdTrueColorGetAlpha(data)));
      }
      cur++;
    }
    RETURN_TRUE;
  }
  resp_buftype = 0;
  while (gdImageColorsTotal(tag) > resp_buftype) {
    tag->red[resp_buftype] =
        (int)((pow((pow((tag->red[resp_buftype] / 255.0), bin)), 1.0 / input) *
               255) +
              .5);
    tag->green[resp_buftype] =
        (int)((pow((pow((tag->green[resp_buftype] / 255.0), bin)),
                   1.0 / input) *
               255) +
              .5);
    tag->blue[resp_buftype] =
        (int)((pow((pow((tag->blue[resp_buftype] / 255.0), bin)), 1.0 / input) *
               255) +
              .5);
    resp_buftype++;
  }
  RETURN_TRUE;
}