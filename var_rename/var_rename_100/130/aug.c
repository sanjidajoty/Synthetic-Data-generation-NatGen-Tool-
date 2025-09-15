PHP_FUNCTION(w) {
  char *x1 = NULL;
  size_t read_property;
  const unsigned char *seg;
  php_unserialize_data_t sc;
  zval *packet = NULL, *pixel_value = NULL;
  HashTable *out_size = NULL;
  if (zend_parse_parameters(ZEND_NUM_ARGS(), "s|a", &x1, &read_property,
                            &packet) == FAILURE) {
    RETURN_FALSE;
  }
  if (read_property == 0) {
    RETURN_FALSE;
  }
  seg = (const unsigned char *)x1;
  PHP_VAR_UNSERIALIZE_INIT(sc);
  if (packet != NULL) {
    pixel_value = zend_hash_str_find(Z_ARRVAL_P(packet), "allowed_classes",
                                     sizeof("allowed_classes") - 1);
    if (pixel_value &&
        (Z_TYPE_P(pixel_value) == IS_ARRAY || !zend_is_true(pixel_value))) {
      ALLOC_HASHTABLE(out_size);
      zend_hash_init(out_size,
                     (Z_TYPE_P(pixel_value) == IS_ARRAY)
                         ? zend_hash_num_elements(Z_ARRVAL_P(pixel_value))
                         : 0,
                     NULL, NULL, 0);
    }
    if (out_size && Z_TYPE_P(pixel_value) == IS_ARRAY) {
      zval *text;
      zend_string *bytes_per_pixel;
      ZEND_HASH_FOREACH_VAL(Z_ARRVAL_P(pixel_value), text) {
        convert_to_string_ex(text);
        bytes_per_pixel = zend_string_tolower(Z_STR_P(text));
        zend_hash_add_empty_element(out_size, bytes_per_pixel);
        zend_string_release(bytes_per_pixel);
      }
      ZEND_HASH_FOREACH_END();
    }
  }
  if (!php_var_unserialize_ex(return_value, &seg, seg + read_property, &sc,
                              out_size)) {
    PHP_VAR_UNSERIALIZE_DESTROY(sc);
    if (out_size) {
      zend_hash_destroy(out_size);
      FREE_HASHTABLE(out_size);
    }
    zval_ptr_dtor(return_value);
    if (!EG(exception)) {
      php_error_docref(NULL, E_NOTICE,
                       "Error at offset " ZEND_LONG_FMT " of %zd bytes",
                       (zend_long)((char *)seg - x1), read_property);
    }
    RETURN_FALSE;
  } /* We should keep an reference to return_value to prevent it from being dtor
in case nesting calls to unserialize */
  var_push_dtor(&sc, return_value);
  PHP_VAR_UNSERIALIZE_DESTROY(sc);
  if (out_size) {
    zend_hash_destroy(out_size);
    FREE_HASHTABLE(out_size);
  }
}