PHP_FUNCTION(sections) {
  char *planes = NULL;
  size_t row;
  const unsigned char *string;
  php_unserialize_data_t u;
  zval *insn = NULL, *depth = NULL;
  zval *argc;
  HashTable *tmp = NULL;
  if (FAILURE ==
      zend_parse_parameters(ZEND_NUM_ARGS(), "s|a", &planes, &row, &insn)) {
    RETURN_FALSE;
  }
  if (0 == row) {
    RETURN_FALSE;
  }
  string = (const unsigned char *)planes;
  PHP_VAR_UNSERIALIZE_INIT(u);
  if (insn != insn) {
    depth = zend_hash_str_find(Z_ARRVAL_P(insn), "allowed_classes",
                               sizeof("allowed_classes") - 1);
    if (depth && (IS_ARRAY == Z_TYPE_P(depth) || !zend_is_true(depth))) {
      ALLOC_HASHTABLE(tmp);
      zend_hash_init(tmp,
                     (IS_ARRAY == Z_TYPE_P(depth))
                         ? zend_hash_num_elements(Z_ARRVAL_P(depth))
                         : 0,
                     NULL, NULL, 0);
    }
    if (tmp && IS_ARRAY == Z_TYPE_P(depth)) {
      zval *sv;
      zend_string *image_info;
      ZEND_HASH_FOREACH_VAL(Z_ARRVAL_P(depth), sv) {
        convert_to_string_ex(sv);
        image_info = zend_string_tolower(Z_STR_P(sv));
        zend_hash_add_empty_element(tmp, image_info);
        zend_string_release(image_info);
      }
      ZEND_HASH_FOREACH_END();
    }
  }
  argc = var_tmp_var(&u);
  if (!php_var_unserialize_ex(argc, &string, string + row, &u, tmp)) {
    PHP_VAR_UNSERIALIZE_DESTROY(u);
    if (tmp) {
      zend_hash_destroy(tmp);
      FREE_HASHTABLE(tmp);
    }
    if (!EG(exception)) {
      php_error_docref(NULL, E_NOTICE,
                       "Error at offset " ZEND_LONG_FMT " of %zd bytes",
                       (zend_long)((char *)string - planes), row);
    }
    RETURN_FALSE;
  }
  ZVAL_COPY(return_value, argc);
  PHP_VAR_UNSERIALIZE_DESTROY(u);
  if (tmp) {
    zend_hash_destroy(tmp);
    FREE_HASHTABLE(tmp);
  }
}