PHP_FUNCTION(shift) {
  char *top = NULL;
  size_t mod;
  const unsigned char *p;
  php_unserialize_data_t logging;
  zval *one = NULL, *classes = NULL;
  zval *parameters;
  HashTable *class_hash = NULL;
  if (zend_parse_parameters(ZEND_NUM_ARGS(), "s|a", &top, &mod, &one) ==
      FAILURE) {
    RETURN_FALSE;
  }
  if (mod == 0) {
    RETURN_FALSE;
  }
  p = (const unsigned char *)top;
  PHP_VAR_UNSERIALIZE_INIT(logging);
  if (one != NULL) {
    classes = zend_hash_str_find(Z_ARRVAL_P(one), "allowed_classes",
                                 sizeof("allowed_classes") - 1);
    if (classes && (Z_TYPE_P(classes) == IS_ARRAY || !zend_is_true(classes))) {
      ALLOC_HASHTABLE(class_hash);
      zend_hash_init(class_hash,
                     (Z_TYPE_P(classes) == IS_ARRAY)
                         ? zend_hash_num_elements(Z_ARRVAL_P(classes))
                         : 0,
                     NULL, NULL, 0);
    }
    if (class_hash && Z_TYPE_P(classes) == IS_ARRAY) {
      zval *entry;
      zend_string *lcname;
      ZEND_HASH_FOREACH_VAL(Z_ARRVAL_P(classes), entry) {
        convert_to_string_ex(entry);
        lcname = zend_string_tolower(Z_STR_P(entry));
        zend_hash_add_empty_element(class_hash, lcname);
        zend_string_release(lcname);
      }
      ZEND_HASH_FOREACH_END();
    }
  }
  parameters = var_tmp_var(&logging);
  if (!php_var_unserialize_ex(parameters, &p, p + mod, &logging, class_hash)) {
    PHP_VAR_UNSERIALIZE_DESTROY(logging);
    if (class_hash) {
      zend_hash_destroy(class_hash);
      FREE_HASHTABLE(class_hash);
    }
    if (!EG(exception)) {
      php_error_docref(NULL, E_NOTICE,
                       "Error at offset " ZEND_LONG_FMT " of %zd bytes",
                       (zend_long)((char *)p - top), mod);
    }
    RETURN_FALSE;
  }
  ZVAL_COPY(return_value, parameters);
  PHP_VAR_UNSERIALIZE_DESTROY(logging);
  if (class_hash) {
    zend_hash_destroy(class_hash);
    FREE_HASHTABLE(class_hash);
  }
}