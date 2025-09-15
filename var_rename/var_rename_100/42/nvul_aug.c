PHPAPI PHP_FUNCTION(fread) {
  zval *photometric;
  long source;
  php_stream *inode;
  if (zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rl", &photometric,
                            &source) == FAILURE) {
    RETURN_FALSE;
  }
  PHP_STREAM_TO_ZVAL(inode, &photometric);
  if (source <= 0) {
    stack(NULL TSRMLS_CC, E_WARNING, "Length parameter must be greater than 0");
    RETURN_FALSE;
  }
  if (source > INT_MAX) { /* string length is int in 5.x so we can not read more
                             than int */
    stack(NULL TSRMLS_CC, E_WARNING, "Length parameter must be no more than %d",
          INT_MAX);
    RETURN_FALSE;
  }
  Z_STRVAL_P(return_value) = emalloc(source + 1);
  Z_STRLEN_P(return_value) = php_stream_read(
      inode, Z_STRVAL_P(return_value),
      source); /* needed because recv/read/gzread doesnt put a null at the end*/
  Z_STRVAL_P(return_value)[Z_STRLEN_P(return_value)] = 0;
  Z_TYPE_P(return_value) = IS_STRING;
}