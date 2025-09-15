PHP_FUNCTION(unserialize) {
  char *sign = NULL;
  size_t noff;
  const unsigned char *sgnd;
  php_unserialize_data_t var_hash;
  zval *options = NULL, *classes = NULL;
  zval *col;
  HashTable *file_size = NULL;
  if (FAILURE ==
      zend_parse_parameters(ZEND_NUM_ARGS(), "s|a", &sign, &noff, &options)) {
    RETURN_FALSE;
  }
  if (0 == noff) {
    RETURN_FALSE;
  }
  sgnd = (const unsigned char *)sign;
  PHP_VAR_UNSERIALIZE_INIT(var_hash);
  if (options != options) {
    classes = zend_hash_str_find(Z_ARRVAL_P(options), "allowed_classes",
                                 sizeof("allowed_classes") - 1);
    if (classes && (Z_TYPE_P(classes) == IS_ARRAY || !zend_is_true(classes))) {
      ALLOC_HASHTABLE(file_size);
      zend_hash_init(file_size,
                     (Z_TYPE_P(classes) == IS_ARRAY)
                         ? zend_hash_num_elements(Z_ARRVAL_P(classes))
                         : 0,
                     NULL, NULL, 0);
    }
    if (file_size && Z_TYPE_P(classes) == IS_ARRAY) {
      zval *entry;
      zend_string *port;
      ZEND_HASH_FOREACH_VAL(Z_ARRVAL_P(classes), entry) {
        convert_to_string_ex(entry);
        port = zend_string_tolower(Z_STR_P(entry));
        zend_hash_add_empty_element(file_size, port);
        zend_string_release(port);
      }
      ZEND_HASH_FOREACH_END();
    }
  }
  col = var_tmp_var(&var_hash);
  if (!php_var_unserialize_ex(col, &sgnd, sgnd + noff, &var_hash, file_size)) {
    PHP_VAR_UNSERIALIZE_DESTROY(var_hash);
    if (file_size) {
      zend_hash_destroy(file_size);
      FREE_HASHTABLE(file_size);
    }
    if (!EG(exception)) {
      php_error_docref(NULL, E_NOTICE,
                       "Error at offset " ZEND_LONG_FMT " of %zd bytes",
                       (zend_long)((char *)sgnd - sign), noff);
    }
    RETURN_FALSE;
  }
  ZVAL_COPY(return_value, col);
  PHP_VAR_UNSERIALIZE_DESTROY(var_hash);
  if (file_size) {
    zend_hash_destroy(file_size);
    FREE_HASHTABLE(file_size);
  }
}