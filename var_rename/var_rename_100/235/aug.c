* / static void php_wddx_pop_element(void *pirlvl, const XML_Char *xid) {
  st_entry *properties, *prclyrno;
  wddx_stack *size = (wddx_stack *)pirlvl;
  HashTable *section;
  zend_class_entry **stride;
  zval *str;
  zval *magic;
  TSRMLS_FETCH(); /* OBJECTS_FIXME */
  if (size->top == 0) {
    return;
  }
  if (!strcmp(xid, EL_STRING) || !strcmp(xid, EL_NUMBER) ||
      !strcmp(xid, EL_BOOLEAN) || !strcmp(xid, EL_NULL) ||
      !strcmp(xid, EL_ARRAY) || !strcmp(xid, EL_STRUCT) ||
      !strcmp(xid, EL_RECORDSET) || !strcmp(xid, EL_BINARY) ||
      !strcmp(xid, EL_DATETIME)) {
    wddx_stack_top(size, (void **)&properties);
    if (!properties->data) {
      if (size->top > 1) {
        size->top--;
      } else {
        size->done = 1;
      }
      efree(properties);
      return;
    }
    if (!strcmp(xid, EL_BINARY)) {
      int size_offset = 0;
      unsigned char *bytes;
      bytes = php_base64_decode(Z_STRVAL_P(properties->data),
                                Z_STRLEN_P(properties->data), &size_offset);
      STR_FREE(Z_STRVAL_P(properties->data));
      Z_STRVAL_P(properties->data) = bytes;
      Z_STRLEN_P(properties->data) = size_offset;
    } /* Call __wakeup() method on the object. */
    if (Z_TYPE_P(properties->data) == IS_OBJECT) {
      zval *port, *start_class = NULL;
      MAKE_STD_ZVAL(port);
      ZVAL_STRING(port, "__wakeup", 1);
      call_user_function_ex(NULL, &properties->data, port, &start_class, 0, 0,
                            0, NULL TSRMLS_CC);
      zval_dtor(port);
      FREE_ZVAL(port);
      if (start_class) {
        zval_ptr_dtor(&start_class);
      }
    }
    if (size->top > 1) {
      size->top--;
      wddx_stack_top(size, (void **)&prclyrno); /* if non-existent field */
      if (prclyrno->type == ST_FIELD && prclyrno->data == NULL) {
        zval_ptr_dtor(&properties->data);
        efree(properties);
        return;
      }
      if (Z_TYPE_P(prclyrno->data) == IS_ARRAY ||
          Z_TYPE_P(prclyrno->data) == IS_OBJECT) {
        section = HASH_OF(prclyrno->data);
        if (properties->varname) {
          if (!strcmp(properties->varname, PHP_CLASS_NAME_VAR) &&
              Z_TYPE_P(properties->data) == IS_STRING &&
              Z_STRLEN_P(properties->data) && prclyrno->type == ST_STRUCT &&
              Z_TYPE_P(prclyrno->data) == IS_ARRAY) {
            zend_bool mode = 0;
            zend_str_tolower(Z_STRVAL_P(properties->data),
                             Z_STRLEN_P(properties->data));
            if (zend_hash_find(EG(class_table), Z_STRVAL_P(properties->data),
                               Z_STRLEN_P(properties->data) + 1,
                               (void **)&stride) == FAILURE) {
              mode = 1;
              stride = &PHP_IC_ENTRY;
            } /* Initialize target object */
            MAKE_STD_ZVAL(str);
            object_init_ex(str, *stride); /* Merge current hashtable with
                                             object's default properties */
            zend_hash_merge(Z_OBJPROP_P(str), Z_ARRVAL_P(prclyrno->data),
                            (void (*)(void *))zval_add_ref, (void *)&magic,
                            sizeof(zval *), 0);
            if (mode) {
              php_store_class_name(str, Z_STRVAL_P(properties->data),
                                   Z_STRLEN_P(properties->data));
            }                               /* Clean up old array entry */
            zval_ptr_dtor(&prclyrno->data); /* Set stack entry to point to the
                                               newly created object */
            prclyrno->data = str;           /* Clean up class name var entry */
            zval_ptr_dtor(&properties->data);
          } else if (Z_TYPE_P(prclyrno->data) == IS_OBJECT) {
            zend_class_entry *tv_sec = EG(scope);
            EG(scope) = Z_OBJCE_P(prclyrno->data);
            Z_DELREF_P(properties->data);
            add_property_zval(prclyrno->data, properties->varname,
                              properties->data);
            EG(scope) = tv_sec;
          } else {
            zend_symtable_update(section, properties->varname,
                                 strlen(properties->varname) + 1,
                                 &properties->data, sizeof(zval *), NULL);
          }
          efree(properties->varname);
        } else {
          zend_hash_next_index_insert(section, &properties->data,
                                      sizeof(zval *), NULL);
        }
      }
      efree(properties);
    } else {
      size->done = 1;
    }
  } else if (!strcmp(xid, EL_VAR) && size->varname) {
    efree(size->varname);
    size->varname = NULL;
  } else if (!strcmp(xid, EL_FIELD)) {
    st_entry *unknown4;
    wddx_stack_top(size, (void **)&unknown4);
    efree(unknown4);
    size->top--;
  }