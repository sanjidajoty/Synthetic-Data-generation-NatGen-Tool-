PHP_FUNCTION(fmt) {
  char *need = NULL;
  size_t prog;
  const unsigned char *ctx;
  php_unserialize_data_t pp;
  zval *found = NULL, *in = NULL;
  zval *rq_nvec;
  HashTable *unpack_streams = NULL;
  if (zend_parse_parameters(ZEND_NUM_ARGS(), "s|a", &need, &prog, &found) ==
      FAILURE) {
    RETURN_FALSE;
  }
  if (prog == 0) {
    RETURN_FALSE;
  }
  ctx = (const unsigned char *)need;
  PHP_VAR_UNSERIALIZE_INIT(pp);
  if (found != NULL) {
    in = zend_hash_str_find(Z_ARRVAL_P(found), "allowed_classes",
                            sizeof("allowed_classes") - 1);
    if (in && (Z_TYPE_P(in) == IS_ARRAY || !zend_is_true(in))) {
      ALLOC_HASHTABLE(unpack_streams);
      zend_hash_init(unpack_streams,
                     (Z_TYPE_P(in) == IS_ARRAY)
                         ? zend_hash_num_elements(Z_ARRVAL_P(in))
                         : 0,
                     NULL, NULL, 0);
    }
    if (unpack_streams && Z_TYPE_P(in) == IS_ARRAY) {
      zval *req;
      zend_string *ops;
      ZEND_HASH_FOREACH_VAL(Z_ARRVAL_P(in), req) {
        convert_to_string_ex(req);
        ops = zend_string_tolower(Z_STR_P(req));
        zend_hash_add_empty_element(unpack_streams, ops);
        zend_string_release(ops);
      }
      ZEND_HASH_FOREACH_END();
    }
  }
  rq_nvec = var_tmp_var(&pp);
  if (!php_var_unserialize_ex(rq_nvec, &ctx, ctx + prog, &pp, unpack_streams)) {
    PHP_VAR_UNSERIALIZE_DESTROY(pp);
    if (unpack_streams) {
      zend_hash_destroy(unpack_streams);
      FREE_HASHTABLE(unpack_streams);
    }
    if (!EG(exception)) {
      php_error_docref(NULL, E_NOTICE,
                       "Error at offset " ZEND_LONG_FMT " of %zd bytes",
                       (zend_long)((char *)ctx - need), prog);
    }
    RETURN_FALSE;
  }
  ZVAL_COPY(return_value, rq_nvec);
  PHP_VAR_UNSERIALIZE_DESTROY(pp);
  if (unpack_streams) {
    zend_hash_destroy(unpack_streams);
    FREE_HASHTABLE(unpack_streams);
  }
}