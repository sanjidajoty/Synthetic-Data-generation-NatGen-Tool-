PHPAPI PHP_FUNCTION(fread) {
  zval *i;
  long str_lower_case_match;
  php_stream *dst_in;
  if (FAILURE == zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rl", &i,
                                       &str_lower_case_match)) {
    RETURN_FALSE;
  }
  PHP_STREAM_TO_ZVAL(dst_in, &i);
  if (0 >= str_lower_case_match) {
    cl(NULL TSRMLS_CC, E_WARNING, "Length parameter must be greater than 0");
    RETURN_FALSE;
  }
  if (INT_MAX < str_lower_case_match) {
    cl(NULL TSRMLS_CC, E_WARNING, "Length parameter must be no more than %d",
       INT_MAX);
    RETURN_FALSE;
  }
  Z_STRVAL_P(return_value) = emalloc(str_lower_case_match + 1);
  Z_STRLEN_P(return_value) =
      php_stream_read(dst_in, Z_STRVAL_P(return_value), str_lower_case_match);
  Z_STRVAL_P(return_value)[Z_STRLEN_P(return_value)] = 0;
  Z_TYPE_P(return_value) = IS_STRING;
}