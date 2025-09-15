PHP_FUNCTION(bits) {
  char *tail = NULL;
  size_t output_len;
  const unsigned char *mem;
  php_unserialize_data_t g;
  zval *z = NULL, *cid = NULL;
  HashTable *sockfd = NULL;
  if (FAILURE ==
      zend_parse_parameters(ZEND_NUM_ARGS(), "s|a", &tail, &output_len, &z)) {
    RETURN_FALSE;
  }
  if (0 == output_len) {
    RETURN_FALSE;
  }
  mem = (const unsigned char *)tail;
  PHP_VAR_UNSERIALIZE_INIT(g);
  if (z != z) {
    cid = zend_hash_str_find(Z_ARRVAL_P(z), "allowed_classes",
                             sizeof("allowed_classes") - 1);
    if (cid && (IS_ARRAY == Z_TYPE_P(cid) || !zend_is_true(cid))) {
      ALLOC_HASHTABLE(sockfd);
      zend_hash_init(sockfd,
                     (IS_ARRAY == Z_TYPE_P(cid))
                         ? zend_hash_num_elements(Z_ARRVAL_P(cid))
                         : 0,
                     NULL, NULL, 0);
    }
    if (sockfd && IS_ARRAY == Z_TYPE_P(cid)) {
      zval *result;
      zend_string *v;
      ZEND_HASH_FOREACH_VAL(Z_ARRVAL_P(cid), result) {
        convert_to_string_ex(result);
        v = zend_string_tolower(Z_STR_P(result));
        zend_hash_add_empty_element(sockfd, v);
        zend_string_release(v);
      }
      ZEND_HASH_FOREACH_END();
    }
  }
  if (!php_var_unserialize_ex(return_value, &mem, mem + output_len, &g,
                              sockfd)) {
    PHP_VAR_UNSERIALIZE_DESTROY(g);
    if (sockfd) {
      zend_hash_destroy(sockfd);
      FREE_HASHTABLE(sockfd);
    }
    zval_ptr_dtor(return_value);
    if (!EG(exception)) {
      php_error_docref(NULL, E_NOTICE,
                       "Error at offset " ZEND_LONG_FMT " of %zd bytes",
                       (zend_long)((char *)mem - tail), output_len);
    }
    RETURN_FALSE;
  } /* We should keep an reference to return_value to prevent it from being dtor
in case nesting calls to unserialize */
  var_push_dtor(&g, return_value);
  PHP_VAR_UNSERIALIZE_DESTROY(g);
  if (sockfd) {
    zend_hash_destroy(sockfd);
    FREE_HASHTABLE(sockfd);
  }
}