* / static void php_wddx_pop_element(void *user_data, const XML_Char *retval) {
  st_entry *cnt, *rsp_iov;
  wddx_stack *stack = (wddx_stack *)user_data;
  HashTable *target_hash;
  zend_class_entry **threshold_image;
  zval *s_addr;
  zval *tmp;
  TSRMLS_FETCH(); /* OBJECTS_FIXME */
  if (stack->top == 0) {
    return;
  }
  if (!strcmp(retval, EL_STRING) || !strcmp(retval, EL_NUMBER) ||
      !strcmp(retval, EL_BOOLEAN) || !strcmp(retval, EL_NULL) ||
      !strcmp(retval, EL_ARRAY) || !strcmp(retval, EL_STRUCT) ||
      !strcmp(retval, EL_RECORDSET) || !strcmp(retval, EL_BINARY) ||
      !strcmp(retval, EL_DATETIME)) {
    wddx_stack_top(stack, (void **)&cnt);
    if (!cnt->data) {
      if (stack->top > 1) {
        stack->top--;
      } else {
        stack->done = 1;
      }
      efree(cnt);
      return;
    }
    if (!strcmp(retval, EL_BINARY)) {
      int off = 0;
      unsigned char *new_str;
      new_str =
          php_base64_decode(Z_STRVAL_P(cnt->data), Z_STRLEN_P(cnt->data), &off);
      STR_FREE(Z_STRVAL_P(cnt->data));
      if (new_str) {
        Z_STRVAL_P(cnt->data) = new_str;
        Z_STRLEN_P(cnt->data) = off;
      } else {
        ZVAL_EMPTY_STRING(cnt->data);
      }
    } /* Call __wakeup() method on the object. */
    if (Z_TYPE_P(cnt->data) == IS_OBJECT) {
      zval *fname, *retval = NULL;
      MAKE_STD_ZVAL(fname);
      ZVAL_STRING(fname, "__wakeup", 1);
      call_user_function_ex(NULL, &cnt->data, fname, &retval, 0, 0, 0,
                            NULL TSRMLS_CC);
      zval_dtor(fname);
      FREE_ZVAL(fname);
      if (retval) {
        zval_ptr_dtor(&retval);
      }
    }
    if (stack->top > 1) {
      stack->top--;
      wddx_stack_top(stack, (void **)&rsp_iov); /* if non-existent field */
      if (rsp_iov->type == ST_FIELD && rsp_iov->data == NULL) {
        zval_ptr_dtor(&cnt->data);
        efree(cnt);
        return;
      }
      if (Z_TYPE_P(rsp_iov->data) == IS_ARRAY ||
          Z_TYPE_P(rsp_iov->data) == IS_OBJECT) {
        target_hash = HASH_OF(rsp_iov->data);
        if (cnt->varname) {
          if (!strcmp(cnt->varname, PHP_CLASS_NAME_VAR) &&
              Z_TYPE_P(cnt->data) == IS_STRING && Z_STRLEN_P(cnt->data) &&
              rsp_iov->type == ST_STRUCT &&
              Z_TYPE_P(rsp_iov->data) == IS_ARRAY) {
            zend_bool bp = 0;
            zend_str_tolower(Z_STRVAL_P(cnt->data), Z_STRLEN_P(cnt->data));
            if (zend_hash_find(EG(class_table), Z_STRVAL_P(cnt->data),
                               Z_STRLEN_P(cnt->data) + 1,
                               (void **)&threshold_image) == FAILURE) {
              bp = 1;
              threshold_image = &PHP_IC_ENTRY;
            } /* Initialize target object */
            MAKE_STD_ZVAL(s_addr);
            object_init_ex(s_addr,
                           *threshold_image); /* Merge current hashtable with
                                                 object's default properties */
            zend_hash_merge(Z_OBJPROP_P(s_addr), Z_ARRVAL_P(rsp_iov->data),
                            (void (*)(void *))zval_add_ref, (void *)&tmp,
                            sizeof(zval *), 0);
            if (bp) {
              php_store_class_name(s_addr, Z_STRVAL_P(cnt->data),
                                   Z_STRLEN_P(cnt->data));
            }                              /* Clean up old array entry */
            zval_ptr_dtor(&rsp_iov->data); /* Set stack entry to point to the
                                              newly created object */
            rsp_iov->data = s_addr;        /* Clean up class name var entry */
            zval_ptr_dtor(&cnt->data);
          } else if (Z_TYPE_P(rsp_iov->data) == IS_OBJECT) {
            zend_class_entry *compression = EG(scope);
            EG(scope) = Z_OBJCE_P(rsp_iov->data);
            Z_DELREF_P(cnt->data);
            add_property_zval(rsp_iov->data, cnt->varname, cnt->data);
            EG(scope) = compression;
          } else {
            zend_symtable_update(target_hash, cnt->varname,
                                 strlen(cnt->varname) + 1, &cnt->data,
                                 sizeof(zval *), NULL);
          }
          efree(cnt->varname);
        } else {
          zend_hash_next_index_insert(target_hash, &cnt->data, sizeof(zval *),
                                      NULL);
        }
      }
      efree(cnt);
    } else {
      stack->done = 1;
    }
  } else if (!strcmp(retval, EL_VAR) && stack->varname) {
    efree(stack->varname);
    stack->varname = NULL;
  } else if (!strcmp(retval, EL_FIELD)) {
    st_entry *ent;
    wddx_stack_top(stack, (void **)&ent);
    efree(ent);
    stack->top--;
  }