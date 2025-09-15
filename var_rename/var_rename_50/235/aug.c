* / static void php_wddx_pop_element(void *marker, const XML_Char *name) {
  st_entry *x0, *ent2;
  wddx_stack *ses = (wddx_stack *)marker;
  HashTable *target_hash;
  zend_class_entry **scanline;
  zval *obj;
  zval *tmp;
  TSRMLS_FETCH(); /* OBJECTS_FIXME */
  if (ses->top == 0) {
    return;
  }
  if (!strcmp(name, EL_STRING) || !strcmp(name, EL_NUMBER) ||
      !strcmp(name, EL_BOOLEAN) || !strcmp(name, EL_NULL) ||
      !strcmp(name, EL_ARRAY) || !strcmp(name, EL_STRUCT) ||
      !strcmp(name, EL_RECORDSET) || !strcmp(name, EL_BINARY) ||
      !strcmp(name, EL_DATETIME)) {
    wddx_stack_top(ses, (void **)&x0);
    if (!x0->data) {
      if (ses->top > 1) {
        ses->top--;
      } else {
        ses->done = 1;
      }
      efree(x0);
      return;
    }
    if (!strcmp(name, EL_BINARY)) {
      int sgnd = 0;
      unsigned char *mrb;
      mrb =
          php_base64_decode(Z_STRVAL_P(x0->data), Z_STRLEN_P(x0->data), &sgnd);
      STR_FREE(Z_STRVAL_P(x0->data));
      Z_STRVAL_P(x0->data) = mrb;
      Z_STRLEN_P(x0->data) = sgnd;
    } /* Call __wakeup() method on the object. */
    if (Z_TYPE_P(x0->data) == IS_OBJECT) {
      zval *fname, *retval = NULL;
      MAKE_STD_ZVAL(fname);
      ZVAL_STRING(fname, "__wakeup", 1);
      call_user_function_ex(NULL, &x0->data, fname, &retval, 0, 0, 0,
                            NULL TSRMLS_CC);
      zval_dtor(fname);
      FREE_ZVAL(fname);
      if (retval) {
        zval_ptr_dtor(&retval);
      }
    }
    if (ses->top > 1) {
      ses->top--;
      wddx_stack_top(ses, (void **)&ent2); /* if non-existent field */
      if (ent2->type == ST_FIELD && ent2->data == NULL) {
        zval_ptr_dtor(&x0->data);
        efree(x0);
        return;
      }
      if (Z_TYPE_P(ent2->data) == IS_ARRAY ||
          Z_TYPE_P(ent2->data) == IS_OBJECT) {
        target_hash = HASH_OF(ent2->data);
        if (x0->varname) {
          if (!strcmp(x0->varname, PHP_CLASS_NAME_VAR) &&
              Z_TYPE_P(x0->data) == IS_STRING && Z_STRLEN_P(x0->data) &&
              ent2->type == ST_STRUCT && Z_TYPE_P(ent2->data) == IS_ARRAY) {
            zend_bool tag_value = 0;
            zend_str_tolower(Z_STRVAL_P(x0->data), Z_STRLEN_P(x0->data));
            if (zend_hash_find(EG(class_table), Z_STRVAL_P(x0->data),
                               Z_STRLEN_P(x0->data) + 1,
                               (void **)&scanline) == FAILURE) {
              tag_value = 1;
              scanline = &PHP_IC_ENTRY;
            } /* Initialize target object */
            MAKE_STD_ZVAL(obj);
            object_init_ex(obj, *scanline); /* Merge current hashtable with
                                               object's default properties */
            zend_hash_merge(Z_OBJPROP_P(obj), Z_ARRVAL_P(ent2->data),
                            (void (*)(void *))zval_add_ref, (void *)&tmp,
                            sizeof(zval *), 0);
            if (tag_value) {
              php_store_class_name(obj, Z_STRVAL_P(x0->data),
                                   Z_STRLEN_P(x0->data));
            }                           /* Clean up old array entry */
            zval_ptr_dtor(&ent2->data); /* Set stack entry to point to the newly
                                           created object */
            ent2->data = obj;           /* Clean up class name var entry */
            zval_ptr_dtor(&x0->data);
          } else if (Z_TYPE_P(ent2->data) == IS_OBJECT) {
            zend_class_entry *old_scope = EG(scope);
            EG(scope) = Z_OBJCE_P(ent2->data);
            Z_DELREF_P(x0->data);
            add_property_zval(ent2->data, x0->varname, x0->data);
            EG(scope) = old_scope;
          } else {
            zend_symtable_update(target_hash, x0->varname,
                                 strlen(x0->varname) + 1, &x0->data,
                                 sizeof(zval *), NULL);
          }
          efree(x0->varname);
        } else {
          zend_hash_next_index_insert(target_hash, &x0->data, sizeof(zval *),
                                      NULL);
        }
      }
      efree(x0);
    } else {
      ses->done = 1;
    }
  } else if (!strcmp(name, EL_VAR) && ses->varname) {
    efree(ses->varname);
    ses->varname = NULL;
  } else if (!strcmp(name, EL_FIELD)) {
    st_entry *opcode;
    wddx_stack_top(ses, (void **)&opcode);
    efree(opcode);
    ses->top--;
  }