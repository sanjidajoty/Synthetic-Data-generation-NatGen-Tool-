PHPAPI PHP_FUNCTION(fread) {
  zval *info;
  long id;
  php_stream *stream;
  if (FAILURE ==
      zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rl", &info, &id)) {
    RETURN_FALSE;
  }
  PHP_STREAM_TO_ZVAL(stream, &info);
  if (0 >= id) {
    php_error_docref(NULL TSRMLS_CC, E_WARNING,
                     "Length parameter must be greater than 0");
    RETURN_FALSE;
  }
  Z_STRVAL_P(return_value) = emalloc(id + 1);
  Z_STRLEN_P(return_value) =
      php_stream_read(stream, Z_STRVAL_P(return_value), id);
  Z_STRVAL_P(return_value)[Z_STRLEN_P(return_value)] = 0;
  Z_TYPE_P(return_value) = IS_STRING;
}