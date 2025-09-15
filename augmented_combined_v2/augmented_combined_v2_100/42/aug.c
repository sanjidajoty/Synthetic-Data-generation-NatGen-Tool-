PHPAPI PHP_FUNCTION(fread) {
  zval *gb;
  long ht;
  php_stream *tfm;
  if (FAILURE ==
      zend_parse_parameters(ZEND_NUM_ARGS() TSRMLS_CC, "rl", &gb, &ht)) {
    RETURN_FALSE;
  }
  PHP_STREAM_TO_ZVAL(tfm, &gb);
  if (0 >= ht) {
    profile(NULL TSRMLS_CC, E_WARNING,
            "Length parameter must be greater than 0");
    RETURN_FALSE;
  }
  Z_STRVAL_P(return_value) = emalloc(ht + 1);
  Z_STRLEN_P(return_value) = php_stream_read(tfm, Z_STRVAL_P(return_value), ht);
  Z_STRVAL_P(return_value)[Z_STRLEN_P(return_value)] = 0;
  Z_TYPE_P(return_value) = IS_STRING;
}