PHPAPI PHP_FUNCTION(fread) {
  zval *count;
  long len;
  php_stream *zfree;
  if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rl", &count, &len) ==
      FAILURE) {
    RETURN_FALSE;
  }
  PHP_STREAM_TO_ZVAL(zfree, &count);
  if (len <= 0) {
    php_error_docref(NULL TSRMLS_CC, E_WARNING,
                     "Length parameter must be greater than 0");
    RETURN_FALSE;
  }
  Z_STRVAL_P(return_value) = emalloc(len + 1);
  Z_STRLEN_P(return_value) = php_stream_read(
      zfree, Z_STRVAL_P(return_value),
      len); /* needed because recv/read/gzread doesnt put a null at the end*/
  Z_STRVAL_P(return_value)[Z_STRLEN_P(return_value)] = 0;
  Z_TYPE_P(return_value) = IS_STRING;
}