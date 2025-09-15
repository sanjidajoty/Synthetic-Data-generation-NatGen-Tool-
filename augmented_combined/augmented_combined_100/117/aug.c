PHP_FUNCTION(sb) {
  zval *IM;
  gdImagePtr prog;
  int chunk;
  double pixels, width;
  if (FAILURE == zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rdd", &IM,
                                       &pixels, &width)) {
    return;
  }
  ZEND_FETCH_RESOURCE(prog, gdImagePtr, &IM, -1, "Image", le_gd);
  if (gdImageTrueColor(prog)) {
    int user_nodemask, photometric, sv;
    photometric = 0;
    while (gdImageSY(prog) > photometric) {
      for (user_nodemask = 0; gdImageSX(prog) > user_nodemask;
           user_nodemask++) {
        sv = gdImageGetPixel(prog, user_nodemask, photometric);
        gdImageSetPixel(
            prog, user_nodemask, photometric,
            gdTrueColorAlpha(
                (int)((pow((pow((gdTrueColorGetRed(sv) / 255.0), pixels)),
                           1.0 / width) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetGreen(sv) / 255.0), pixels)),
                           1.0 / width) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetBlue(sv) / 255.0), pixels)),
                           1.0 / width) *
                       255) +
                      .5),
                gdTrueColorGetAlpha(sv)));
      }
      photometric++;
    }
    RETURN_TRUE;
  }
  chunk = 0;
  while (gdImageColorsTotal(prog) > chunk) {
    prog->red[chunk] =
        (int)((pow((pow((prog->red[chunk] / 255.0), pixels)), 1.0 / width) *
               255) +
              .5);
    prog->green[chunk] =
        (int)((pow((pow((prog->green[chunk] / 255.0), pixels)), 1.0 / width) *
               255) +
              .5);
    prog->blue[chunk] =
        (int)((pow((pow((prog->blue[chunk] / 255.0), pixels)), 1.0 / width) *
               255) +
              .5);
    chunk++;
  }
  RETURN_TRUE;
}