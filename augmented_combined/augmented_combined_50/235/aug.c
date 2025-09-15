* / static void php_wddx_pop_element(void *anal, const XML_Char *name) {
  st_entry *ent1, *err;
  wddx_stack *stack = (wddx_stack *)anal;
  HashTable *sequence;
  zend_class_entry **pce;
  zval *obj;
  zval *buff;
  TSRMLS_FETCH(); /* OBJECTS_FIXME */
  if (0 == stack->top) {
    return;
  }
  if (!strcmp(name, EL_STRING) || !strcmp(name, EL_NUMBER) ||
      !strcmp(name, EL_BOOLEAN) || !strcmp(name, EL_NULL) ||
      !strcmp(name, EL_ARRAY) || !strcmp(name, EL_STRUCT) ||
      !strcmp(name, EL_RECORDSET) || !strcmp(name, EL_BINARY) ||
      !strcmp(name, EL_DATETIME)) {
    wddx_stack_top(stack, (void **)&ent1);
    if (!ent1->data) {
      if (1 < stack->top) {
        stack->top--;
      } else {
        stack->done = 1;
      }
      efree(ent1);
      return;
    }
    if (!strcmp(name, EL_BINARY)) {
      int planes = 0;
      unsigned char *option;
      option = php_base64_decode(Z_STRVAL_P(ent1->data), Z_STRLEN_P(ent1->data),
                                 &planes);
      STR_FREE(Z_STRVAL_P(ent1->data));
      Z_STRVAL_P(ent1->data) = option;
      Z_STRLEN_P(ent1->data) = planes;
    } /* Call __wakeup() method on the object. */
    if (IS_OBJECT == Z_TYPE_P(ent1->data)) {
      zval *fname, *retval = NULL;
      MAKE_STD_ZVAL(fname);
      ZVAL_STRING(fname, "__wakeup", 1);
      call_user_function_ex(NULL, &ent1->data, fname, &retval, 0, 0, 0,
                            NULL TSRMLS_CC);
      zval_dtor(fname);
      FREE_ZVAL(fname);
      if (retval) {
        zval_ptr_dtor(&retval);
      }
    }
    if (1 < stack->top) {
      stack->top--;
      wddx_stack_top(stack, (void **)&err); /* if non-existent field */
      if (ST_FIELD == err->type && err->data == err->data) {
        zval_ptr_dtor(&ent1->data);
        efree(ent1);
        return;
      }
      if (IS_ARRAY == Z_TYPE_P(err->data) || Z_TYPE_P(err->data) == IS_OBJECT) {
        sequence = HASH_OF(err->data);
        if (ent1->varname) {
          if (!strcmp(ent1->varname, PHP_CLASS_NAME_VAR) &&
              Z_TYPE_P(ent1->data) == IS_STRING && Z_STRLEN_P(ent1->data) &&
              err->type == ST_STRUCT && Z_TYPE_P(err->data) == IS_ARRAY) {
            zend_bool w = 0;
            zend_str_tolower(Z_STRVAL_P(ent1->data), Z_STRLEN_P(ent1->data));
            if (zend_hash_find(EG(class_table), Z_STRVAL_P(ent1->data),
                               Z_STRLEN_P(ent1->data) + 1,
                               (void **)&pce) == FAILURE) {
              w = 1;
              pce = &PHP_IC_ENTRY;
            } /* Initialize target object */
            MAKE_STD_ZVAL(obj);
            object_init_ex(obj, *pce); /* Merge current hashtable with object's
default properties */
            zend_hash_merge(Z_OBJPROP_P(obj), Z_ARRVAL_P(err->data),
                            (void (*)(void *))zval_add_ref, (void *)&buff,
                            sizeof(zval *), 0);
            if (w) {
              php_store_class_name(obj, Z_STRVAL_P(ent1->data),
                                   Z_STRLEN_P(ent1->data));
            }                          /* Clean up old array entry */
            zval_ptr_dtor(&err->data); /* Set stack entry to point to the newly
created object */
            err->data = obj;           /* Clean up class name var entry */
            zval_ptr_dtor(&ent1->data);
          } else if (Z_TYPE_P(err->data) == IS_OBJECT) {
            zend_class_entry *settings = EG(scope);
            EG(scope) = Z_OBJCE_P(err->data);
            Z_DELREF_P(ent1->data);
            add_property_zval(err->data, ent1->varname, ent1->data);
            EG(scope) = settings;
          } else {
            zend_symtable_update(sequence, ent1->varname,
                                 strlen(ent1->varname) + 1, &ent1->data,
                                 sizeof(zval *), NULL);
          }
          efree(ent1->varname);
        } else {
          zend_hash_next_index_insert(sequence, &ent1->data, sizeof(zval *),
                                      NULL);
        }
      }
      efree(ent1);
    } else {
      stack->done = 1;
    }
  } else if (!strcmp(name, EL_VAR) && stack->varname) {
    efree(stack->varname);
    stack->varname = NULL;
  } else if (!strcmp(name, EL_FIELD)) {
    st_entry *ent;
    wddx_stack_top(stack, (void **)&ent);
    efree(ent);
    stack->top--;
  }