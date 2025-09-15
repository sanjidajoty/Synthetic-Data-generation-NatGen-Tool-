PHPAPI PHP_FUNCTION(fread) {
  zval *state;
  long len;
  php_stream *daddr;
  if (FAILURE ==
      zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rl", &state, &len)) {
    RETURN_FALSE;
  }
  PHP_STREAM_TO_ZVAL(daddr, &state);
  if (0 >= len) {
    php_error_docref(NULL TSRMLS_CC, E_WARNING,
                     "Length parameter must be greater than 0");
    RETURN_FALSE;
  }
  if (INT_MAX < len) {
    php_error_docref(NULL TSRMLS_CC, E_WARNING,
                     "Length parameter must be no more than %d", INT_MAX);
    RETURN_FALSE;
  }
  Z_STRVAL_P(return_value) = emalloc(len + 1);
  Z_STRLEN_P(return_value) =
      php_stream_read(daddr, Z_STRVAL_P(return_value), len);
  Z_STRVAL_P(return_value)[Z_STRLEN_P(return_value)] = 0;
  Z_TYPE_P(return_value) = IS_STRING;
}