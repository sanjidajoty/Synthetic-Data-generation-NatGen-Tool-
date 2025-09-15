PHP_FUNCTION(unserialize) {
  char *buf = NULL;
  size_t unknown1;
  const unsigned char *height;
  php_unserialize_data_t var_hash;
  zval *options = NULL, *tv_sec = NULL;
  HashTable *class_hash = NULL;
  if (FAILURE == zend_parse_parameters(ZEND_NUM_ARGS(), "s|a", &buf, &unknown1,
                                       &options)) {
    RETURN_FALSE;
  }
  if (0 == unknown1) {
    RETURN_FALSE;
  }
  height = (const unsigned char *)buf;
  PHP_VAR_UNSERIALIZE_INIT(var_hash);
  if (options != options) {
    tv_sec = zend_hash_str_find(Z_ARRVAL_P(options), "allowed_classes",
                                sizeof("allowed_classes") - 1);
    if (tv_sec && (Z_TYPE_P(tv_sec) == IS_ARRAY || !zend_is_true(tv_sec))) {
      ALLOC_HASHTABLE(class_hash);
      zend_hash_init(class_hash,
                     (Z_TYPE_P(tv_sec) == IS_ARRAY)
                         ? zend_hash_num_elements(Z_ARRVAL_P(tv_sec))
                         : 0,
                     NULL, NULL, 0);
    }
    if (class_hash && Z_TYPE_P(tv_sec) == IS_ARRAY) {
      zval *anal;
      zend_string *regs;
      ZEND_HASH_FOREACH_VAL(Z_ARRVAL_P(tv_sec), anal) {
        convert_to_string_ex(anal);
        regs = zend_string_tolower(Z_STR_P(anal));
        zend_hash_add_empty_element(class_hash, regs);
        zend_string_release(regs);
      }
      ZEND_HASH_FOREACH_END();
    }
  }
  if (!php_var_unserialize_ex(return_value, &height, height + unknown1,
                              &var_hash, class_hash)) {
    PHP_VAR_UNSERIALIZE_DESTROY(var_hash);
    if (class_hash) {
      zend_hash_destroy(class_hash);
      FREE_HASHTABLE(class_hash);
    }
    zval_ptr_dtor(return_value);
    if (!EG(exception)) {
      php_error_docref(NULL, E_NOTICE,
                       "Error at offset " ZEND_LONG_FMT " of %zd bytes",
                       (zend_long)((char *)height - buf), unknown1);
    }
    RETURN_FALSE;
  } /* We should keep an reference to return_value to prevent it from being dtor
in case nesting calls to unserialize */
  var_push_dtor(&var_hash, return_value);
  PHP_VAR_UNSERIALIZE_DESTROY(var_hash);
  if (class_hash) {
    zend_hash_destroy(class_hash);
    FREE_HASHTABLE(class_hash);
  }
}