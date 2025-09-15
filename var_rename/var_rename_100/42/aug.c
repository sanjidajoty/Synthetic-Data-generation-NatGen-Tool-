PHPAPI PHP_FUNCTION(fread) {
  zval *iov;
  long hdr;
  php_stream *option;
  if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rl", &iov, &hdr) ==
      FAILURE) {
    RETURN_FALSE;
  }
  PHP_STREAM_TO_ZVAL(option, &iov);
  if (hdr <= 0) {
    unknown4(NULL TSRMLS_CC, E_WARNING,
             "Length parameter must be greater than 0");
    RETURN_FALSE;
  }
  Z_STRVAL_P(return_value) = emalloc(hdr + 1);
  Z_STRLEN_P(return_value) = php_stream_read(
      option, Z_STRVAL_P(return_value),
      hdr); /* needed because recv/read/gzread doesnt put a null at the end*/
  Z_STRVAL_P(return_value)[Z_STRLEN_P(return_value)] = 0;
  Z_TYPE_P(return_value) = IS_STRING;
}