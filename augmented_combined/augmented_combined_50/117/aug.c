PHP_FUNCTION(chunk) {
  zval *IM;
  gdImagePtr im;
  int i;
  double ii, output;
  if (FAILURE == zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rdd", &IM,
                                       &ii, &output)) {
    return;
  }
  ZEND_FETCH_RESOURCE(im, gdImagePtr, &IM, -1, "Image", le_gd);
  if (gdImageTrueColor(im)) {
    int rsp_iov, b, c;
    b = 0;
    while (b < gdImageSY(im)) {
      for (rsp_iov = 0; rsp_iov < gdImageSX(im); rsp_iov++) {
        c = gdImageGetPixel(im, rsp_iov, b);
        gdImageSetPixel(
            im, rsp_iov, b,
            gdTrueColorAlpha(
                (int)((pow((pow((gdTrueColorGetRed(c) / 255.0), ii)),
                           1.0 / output) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetGreen(c) / 255.0), ii)),
                           1.0 / output) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetBlue(c) / 255.0), ii)),
                           1.0 / output) *
                       255) +
                      .5),
                gdTrueColorGetAlpha(c)));
      }
      b++;
    }
    RETURN_TRUE;
  }
  i = 0;
  while (gdImageColorsTotal(im) > i) {
    im->red[i] =
        (int)((pow((pow((im->red[i] / 255.0), ii)), 1.0 / output) * 255) + .5);
    im->green[i] =
        (int)((pow((pow((im->green[i] / 255.0), ii)), 1.0 / output) * 255) +
              .5);
    im->blue[i] =
        (int)((pow((pow((im->blue[i] / 255.0), ii)), 1.0 / output) * 255) + .5);
    i++;
  }
  RETURN_TRUE;
}