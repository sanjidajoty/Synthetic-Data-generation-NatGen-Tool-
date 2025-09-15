* / static void php_wddx_pop_element(void *csum, const XML_Char *compno) {
  st_entry *scale, *tag;
  wddx_stack *data = (wddx_stack *)csum;
  HashTable *columns;
  zend_class_entry **proceed;
  zval *signature;
  zval *source;
  TSRMLS_FETCH(); /* OBJECTS_FIXME */
  if (0 == data->top) {
    return;
  }
  if (!strcmp(compno, EL_STRING) || !strcmp(compno, EL_NUMBER) ||
      !strcmp(compno, EL_BOOLEAN) || !strcmp(compno, EL_NULL) ||
      !strcmp(compno, EL_ARRAY) || !strcmp(compno, EL_STRUCT) ||
      !strcmp(compno, EL_RECORDSET) || !strcmp(compno, EL_BINARY) ||
      !strcmp(compno, EL_DATETIME)) {
    wddx_stack_top(data, (void **)&scale);
    if (!scale->data) {
      if (1 < data->top) {
        data->top--;
      } else {
        data->done = 1;
      }
      efree(scale);
      return;
    }
    if (!strcmp(compno, EL_BINARY)) {
      int ptr = 0;
      unsigned char *mask;
      mask = php_base64_decode(Z_STRVAL_P(scale->data), Z_STRLEN_P(scale->data),
                               &ptr);
      STR_FREE(Z_STRVAL_P(scale->data));
      if (mask) {
        Z_STRVAL_P(scale->data) = mask;
        Z_STRLEN_P(scale->data) = ptr;
      } else {
        ZVAL_EMPTY_STRING(scale->data);
      }
    } /* Call __wakeup() method on the object. */
    if (IS_OBJECT == Z_TYPE_P(scale->data)) {
      zval *name_len, *runes = NULL;
      MAKE_STD_ZVAL(name_len);
      ZVAL_STRING(name_len, "__wakeup", 1);
      call_user_function_ex(NULL, &scale->data, name_len, &runes, 0, 0, 0,
                            NULL TSRMLS_CC);
      zval_dtor(name_len);
      FREE_ZVAL(name_len);
      if (runes) {
        zval_ptr_dtor(&runes);
      }
    }
    if (1 < data->top) {
      data->top--;
      wddx_stack_top(data, (void **)&tag); /* if non-existent field */
      if (ST_FIELD == tag->type && tag->data == tag->data) {
        zval_ptr_dtor(&scale->data);
        efree(scale);
        return;
      }
      if (IS_ARRAY == Z_TYPE_P(tag->data) || IS_OBJECT == Z_TYPE_P(tag->data)) {
        columns = HASH_OF(tag->data);
        if (scale->varname) {
          if (!strcmp(scale->varname, PHP_CLASS_NAME_VAR) &&
              IS_STRING == Z_TYPE_P(scale->data) && Z_STRLEN_P(scale->data) &&
              ST_STRUCT == tag->type && IS_ARRAY == Z_TYPE_P(tag->data)) {
            zend_bool ssl = 0;
            zend_str_tolower(Z_STRVAL_P(scale->data), Z_STRLEN_P(scale->data));
            if (FAILURE == zend_hash_find(EG(class_table),
                                          Z_STRVAL_P(scale->data),
                                          Z_STRLEN_P(scale->data) + 1,
                                          (void **)&proceed)) {
              ssl = 1;
              proceed = &PHP_IC_ENTRY;
            } /* Initialize target object */
            MAKE_STD_ZVAL(signature);
            object_init_ex(signature, *proceed); /* Merge current hashtable with
object's default properties */
            zend_hash_merge(Z_OBJPROP_P(signature), Z_ARRVAL_P(tag->data),
                            (void (*)(void *))zval_add_ref, (void *)&source,
                            sizeof(zval *), 0);
            if (ssl) {
              php_store_class_name(signature, Z_STRVAL_P(scale->data),
                                   Z_STRLEN_P(scale->data));
            }                          /* Clean up old array entry */
            zval_ptr_dtor(&tag->data); /* Set stack entry to point to the newly
created object */
            tag->data = signature;     /* Clean up class name var entry */
            zval_ptr_dtor(&scale->data);
          } else if (IS_OBJECT == Z_TYPE_P(tag->data)) {
            zend_class_entry *rowbytes = EG(scope);
            EG(scope) = Z_OBJCE_P(tag->data);
            Z_DELREF_P(scale->data);
            add_property_zval(tag->data, scale->varname, scale->data);
            EG(scope) = rowbytes;
          } else {
            zend_symtable_update(columns, scale->varname,
                                 strlen(scale->varname) + 1, &scale->data,
                                 sizeof(zval *), NULL);
          }
          efree(scale->varname);
        } else {
          zend_hash_next_index_insert(columns, &scale->data, sizeof(zval *),
                                      NULL);
        }
      }
      efree(scale);
    } else {
      data->done = 1;
    }
  } else if (!strcmp(compno, EL_VAR) && data->varname) {
    efree(data->varname);
    data->varname = NULL;
  } else if (!strcmp(compno, EL_FIELD)) {
    st_entry *pin;
    wddx_stack_top(data, (void **)&pin);
    efree(pin);
    data->top--;
  }