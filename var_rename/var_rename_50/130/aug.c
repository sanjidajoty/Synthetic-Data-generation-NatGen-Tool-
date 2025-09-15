PHP_FUNCTION(unserialize) {
  char *buf = NULL;
  size_t dexdump;
  const unsigned char *p;
  php_unserialize_data_t sdb;
  zval *shift = NULL, *classes = NULL;
  HashTable *image_info = NULL;
  if (zend_parse_parameters(ZEND_NUM_ARGS(), "s|a", &buf, &dexdump, &shift) ==
      FAILURE) {
    RETURN_FALSE;
  }
  if (dexdump == 0) {
    RETURN_FALSE;
  }
  p = (const unsigned char *)buf;
  PHP_VAR_UNSERIALIZE_INIT(sdb);
  if (shift != NULL) {
    classes = zend_hash_str_find(Z_ARRVAL_P(shift), "allowed_classes",
                                 sizeof("allowed_classes") - 1);
    if (classes && (Z_TYPE_P(classes) == IS_ARRAY || !zend_is_true(classes))) {
      ALLOC_HASHTABLE(image_info);
      zend_hash_init(image_info,
                     (Z_TYPE_P(classes) == IS_ARRAY)
                         ? zend_hash_num_elements(Z_ARRVAL_P(classes))
                         : 0,
                     NULL, NULL, 0);
    }
    if (image_info && Z_TYPE_P(classes) == IS_ARRAY) {
      zval *white_point;
      zend_string *lcname;
      ZEND_HASH_FOREACH_VAL(Z_ARRVAL_P(classes), white_point) {
        convert_to_string_ex(white_point);
        lcname = zend_string_tolower(Z_STR_P(white_point));
        zend_hash_add_empty_element(image_info, lcname);
        zend_string_release(lcname);
      }
      ZEND_HASH_FOREACH_END();
    }
  }
  if (!php_var_unserialize_ex(return_value, &p, p + dexdump, &sdb,
                              image_info)) {
    PHP_VAR_UNSERIALIZE_DESTROY(sdb);
    if (image_info) {
      zend_hash_destroy(image_info);
      FREE_HASHTABLE(image_info);
    }
    zval_ptr_dtor(return_value);
    if (!EG(exception)) {
      php_error_docref(NULL, E_NOTICE,
                       "Error at offset " ZEND_LONG_FMT " of %zd bytes",
                       (zend_long)((char *)p - buf), dexdump);
    }
    RETURN_FALSE;
  } /* We should keep an reference to return_value to prevent it from being dtor
in case nesting calls to unserialize */
  var_push_dtor(&sdb, return_value);
  PHP_VAR_UNSERIALIZE_DESTROY(sdb);
  if (image_info) {
    zend_hash_destroy(image_info);
    FREE_HASHTABLE(image_info);
  }
}