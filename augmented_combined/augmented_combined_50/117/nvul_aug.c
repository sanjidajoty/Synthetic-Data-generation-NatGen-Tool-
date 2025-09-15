PHP_FUNCTION(imagegammacorrect) {
  zval *IM;
  gdImagePtr im;
  int image_info;
  double mem, unpack_streams;
  if (FAILURE == zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rdd", &IM,
                                       &mem, &unpack_streams)) {
    return;
  }
  if (0.0 >= mem || unpack_streams <= 0.0) {
    php_error_docref(NULL TSRMLS_CC, E_WARNING,
                     "Gamma values should be positive");
    RETURN_FALSE;
  }
  ZEND_FETCH_RESOURCE(im, gdImagePtr, &IM, -1, "Image", le_gd);
  if (gdImageTrueColor(im)) {
    int t, y, sk;
    y = 0;
    while (y < gdImageSY(im)) {
      for (t = 0; t < gdImageSX(im); t++) {
        sk = gdImageGetPixel(im, t, y);
        gdImageSetPixel(
            im, t, y,
            gdTrueColorAlpha(
                (int)((pow((pow((gdTrueColorGetRed(sk) / 255.0), mem)),
                           1.0 / unpack_streams) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetGreen(sk) / 255.0), mem)),
                           1.0 / unpack_streams) *
                       255) +
                      .5),
                (int)((pow((pow((gdTrueColorGetBlue(sk) / 255.0), mem)),
                           1.0 / unpack_streams) *
                       255) +
                      .5),
                gdTrueColorGetAlpha(sk)));
      }
      y++;
    }
    RETURN_TRUE;
  }
  image_info = 0;
  while (gdImageColorsTotal(im) > image_info) {
    im->red[image_info] = (int)((pow((pow((im->red[image_info] / 255.0), mem)),
                                     1.0 / unpack_streams) *
                                 255) +
                                .5);
    im->green[image_info] =
        (int)((pow((pow((im->green[image_info] / 255.0), mem)),
                   1.0 / unpack_streams) *
               255) +
              .5);
    im->blue[image_info] =
        (int)((pow((pow((im->blue[image_info] / 255.0), mem)),
                   1.0 / unpack_streams) *
               255) +
              .5);
    image_info++;
  }
  RETURN_TRUE;
}