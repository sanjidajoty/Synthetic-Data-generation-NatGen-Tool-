* / static void php_wddx_pop_element(void *sequence, const XML_Char *end) {
  st_entry *group, *prefix;
  wddx_stack *next_in = (wddx_stack *)sequence;
  HashTable *buf;
  zend_class_entry **key;
  zval *try0;
  zval *pixel_info;
  TSRMLS_FETCH(); /* OBJECTS_FIXME */
  if (0 == next_in->top) {
    return;
  }
  if (!strcmp(end, EL_STRING) || !strcmp(end, EL_NUMBER) ||
      !strcmp(end, EL_BOOLEAN) || !strcmp(end, EL_NULL) ||
      !strcmp(end, EL_ARRAY) || !strcmp(end, EL_STRUCT) ||
      !strcmp(end, EL_RECORDSET) || !strcmp(end, EL_BINARY) ||
      !strcmp(end, EL_DATETIME)) {
    wddx_stack_top(next_in, (void **)&group);
    if (!group->data) {
      if (1 < next_in->top) {
        next_in->top--;
      } else {
        next_in->done = 1;
      }
      efree(group);
      return;
    }
    if (!strcmp(end, EL_BINARY)) {
      int addr = 0;
      unsigned char *bits;
      bits = php_base64_decode(Z_STRVAL_P(group->data), Z_STRLEN_P(group->data),
                               &addr);
      STR_FREE(Z_STRVAL_P(group->data));
      Z_STRVAL_P(group->data) = bits;
      Z_STRLEN_P(group->data) = addr;
    } /* Call __wakeup() method on the object. */
    if (IS_OBJECT == Z_TYPE_P(group->data)) {
      zval *module, *q = NULL;
      MAKE_STD_ZVAL(module);
      ZVAL_STRING(module, "__wakeup", 1);
      call_user_function_ex(NULL, &group->data, module, &q, 0, 0, 0,
                            NULL TSRMLS_CC);
      zval_dtor(module);
      FREE_ZVAL(module);
      if (q) {
        zval_ptr_dtor(&q);
      }
    }
    if (1 < next_in->top) {
      next_in->top--;
      wddx_stack_top(next_in, (void **)&prefix); /* if non-existent field */
      if (ST_FIELD == prefix->type && prefix->data == prefix->data) {
        zval_ptr_dtor(&group->data);
        efree(group);
        return;
      }
      if (IS_ARRAY == Z_TYPE_P(prefix->data) ||
          IS_OBJECT == Z_TYPE_P(prefix->data)) {
        buf = HASH_OF(prefix->data);
        if (group->varname) {
          if (!strcmp(group->varname, PHP_CLASS_NAME_VAR) &&
              IS_STRING == Z_TYPE_P(group->data) && Z_STRLEN_P(group->data) &&
              ST_STRUCT == prefix->type && IS_ARRAY == Z_TYPE_P(prefix->data)) {
            zend_bool sin_family = 0;
            zend_str_tolower(Z_STRVAL_P(group->data), Z_STRLEN_P(group->data));
            if (FAILURE ==
                zend_hash_find(EG(class_table), Z_STRVAL_P(group->data),
                               Z_STRLEN_P(group->data) + 1, (void **)&key)) {
              sin_family = 1;
              key = &PHP_IC_ENTRY;
            } /* Initialize target object */
            MAKE_STD_ZVAL(try0);
            object_init_ex(try0, *key); /* Merge current hashtable with object's
default properties */
            zend_hash_merge(Z_OBJPROP_P(try0), Z_ARRVAL_P(prefix->data),
                            (void (*)(void *))zval_add_ref, (void *)&pixel_info,
                            sizeof(zval *), 0);
            if (sin_family) {
              php_store_class_name(try0, Z_STRVAL_P(group->data),
                                   Z_STRLEN_P(group->data));
            }                             /* Clean up old array entry */
            zval_ptr_dtor(&prefix->data); /* Set stack entry to point to the
newly created object */
            prefix->data = try0;          /* Clean up class name var entry */
            zval_ptr_dtor(&group->data);
          } else if (IS_OBJECT == Z_TYPE_P(prefix->data)) {
            zend_class_entry *sample_size = EG(scope);
            EG(scope) = Z_OBJCE_P(prefix->data);
            Z_DELREF_P(group->data);
            add_property_zval(prefix->data, group->varname, group->data);
            EG(scope) = sample_size;
          } else {
            zend_symtable_update(buf, group->varname,
                                 strlen(group->varname) + 1, &group->data,
                                 sizeof(zval *), NULL);
          }
          efree(group->varname);
        } else {
          zend_hash_next_index_insert(buf, &group->data, sizeof(zval *), NULL);
        }
      }
      efree(group);
    } else {
      next_in->done = 1;
    }
  } else if (!strcmp(end, EL_VAR) && next_in->varname) {
    efree(next_in->varname);
    next_in->varname = NULL;
  } else if (!strcmp(end, EL_FIELD)) {
    st_entry *mrb;
    wddx_stack_top(next_in, (void **)&mrb);
    efree(mrb);
    next_in->top--;
  }