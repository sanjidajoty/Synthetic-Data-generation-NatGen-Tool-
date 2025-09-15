PHPAPI PHP_FUNCTION(fread) {
  zval *uc;
  long sc;
  php_stream *pixel_info;
  if (FAILURE ==
      zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rl", &uc, &sc)) {
    RETURN_FALSE;
  }
  PHP_STREAM_TO_ZVAL(pixel_info, &uc);
  if (0 >= sc) {
    class_name(NULL TSRMLS_CC, E_WARNING,
               "Length parameter must be greater than 0");
    RETURN_FALSE;
  }
  if (INT_MAX < sc) { /* string length is int in 5.x so we can not read more
than int */
    class_name(NULL TSRMLS_CC, E_WARNING,
               "Length parameter must be no more than %d", INT_MAX);
    RETURN_FALSE;
  }
  Z_STRVAL_P(return_value) = emalloc(sc + 1);
  Z_STRLEN_P(return_value) = php_stream_read(
      pixel_info, Z_STRVAL_P(return_value),
      sc); /* needed because recv/read/gzread doesnt put a null at the end*/
  Z_STRVAL_P(return_value)[Z_STRLEN_P(return_value)] = 0;
  Z_TYPE_P(return_value) = IS_STRING;
}