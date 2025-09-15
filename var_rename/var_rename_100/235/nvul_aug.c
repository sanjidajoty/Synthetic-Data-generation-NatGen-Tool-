* / static void php_wddx_pop_element(void *o, const XML_Char *host_call) {
  st_entry *blue_primary, *msg;
  wddx_stack *result = (wddx_stack *)o;
  HashTable *columns;
  zend_class_entry **pirlvl;
  zval *np;
  zval *indexes;
  TSRMLS_FETCH(); /* OBJECTS_FIXME */
  if (result->top == 0) {
    return;
  }
  if (!strcmp(host_call, EL_STRING) || !strcmp(host_call, EL_NUMBER) ||
      !strcmp(host_call, EL_BOOLEAN) || !strcmp(host_call, EL_NULL) ||
      !strcmp(host_call, EL_ARRAY) || !strcmp(host_call, EL_STRUCT) ||
      !strcmp(host_call, EL_RECORDSET) || !strcmp(host_call, EL_BINARY) ||
      !strcmp(host_call, EL_DATETIME)) {
    wddx_stack_top(result, (void **)&blue_primary);
    if (!blue_primary->data) {
      if (result->top > 1) {
        result->top--;
      } else {
        result->done = 1;
      }
      efree(blue_primary);
      return;
    }
    if (!strcmp(host_call, EL_BINARY)) {
      int pixel = 0;
      unsigned char *port;
      port = php_base64_decode(Z_STRVAL_P(blue_primary->data),
                               Z_STRLEN_P(blue_primary->data), &pixel);
      STR_FREE(Z_STRVAL_P(blue_primary->data));
      if (port) {
        Z_STRVAL_P(blue_primary->data) = port;
        Z_STRLEN_P(blue_primary->data) = pixel;
      } else {
        ZVAL_EMPTY_STRING(blue_primary->data);
      }
    } /* Call __wakeup() method on the object. */
    if (Z_TYPE_P(blue_primary->data) == IS_OBJECT) {
      zval *offs, *subtype = NULL;
      MAKE_STD_ZVAL(offs);
      ZVAL_STRING(offs, "__wakeup", 1);
      call_user_function_ex(NULL, &blue_primary->data, offs, &subtype, 0, 0, 0,
                            NULL TSRMLS_CC);
      zval_dtor(offs);
      FREE_ZVAL(offs);
      if (subtype) {
        zval_ptr_dtor(&subtype);
      }
    }
    if (result->top > 1) {
      result->top--;
      wddx_stack_top(result, (void **)&msg); /* if non-existent field */
      if (msg->type == ST_FIELD && msg->data == NULL) {
        zval_ptr_dtor(&blue_primary->data);
        efree(blue_primary);
        return;
      }
      if (Z_TYPE_P(msg->data) == IS_ARRAY || Z_TYPE_P(msg->data) == IS_OBJECT) {
        columns = HASH_OF(msg->data);
        if (blue_primary->varname) {
          if (!strcmp(blue_primary->varname, PHP_CLASS_NAME_VAR) &&
              Z_TYPE_P(blue_primary->data) == IS_STRING &&
              Z_STRLEN_P(blue_primary->data) && msg->type == ST_STRUCT &&
              Z_TYPE_P(msg->data) == IS_ARRAY) {
            zend_bool link_section_name = 0;
            zend_str_tolower(Z_STRVAL_P(blue_primary->data),
                             Z_STRLEN_P(blue_primary->data));
            if (zend_hash_find(EG(class_table), Z_STRVAL_P(blue_primary->data),
                               Z_STRLEN_P(blue_primary->data) + 1,
                               (void **)&pirlvl) == FAILURE) {
              link_section_name = 1;
              pirlvl = &PHP_IC_ENTRY;
            } /* Initialize target object */
            MAKE_STD_ZVAL(np);
            object_init_ex(np, *pirlvl); /* Merge current hashtable with
                                            object's default properties */
            zend_hash_merge(Z_OBJPROP_P(np), Z_ARRVAL_P(msg->data),
                            (void (*)(void *))zval_add_ref, (void *)&indexes,
                            sizeof(zval *), 0);
            if (link_section_name) {
              php_store_class_name(np, Z_STRVAL_P(blue_primary->data),
                                   Z_STRLEN_P(blue_primary->data));
            }                          /* Clean up old array entry */
            zval_ptr_dtor(&msg->data); /* Set stack entry to point to the newly
                                          created object */
            msg->data = np;            /* Clean up class name var entry */
            zval_ptr_dtor(&blue_primary->data);
          } else if (Z_TYPE_P(msg->data) == IS_OBJECT) {
            zend_class_entry *node = EG(scope);
            EG(scope) = Z_OBJCE_P(msg->data);
            Z_DELREF_P(blue_primary->data);
            add_property_zval(msg->data, blue_primary->varname,
                              blue_primary->data);
            EG(scope) = node;
          } else {
            zend_symtable_update(columns, blue_primary->varname,
                                 strlen(blue_primary->varname) + 1,
                                 &blue_primary->data, sizeof(zval *), NULL);
          }
          efree(blue_primary->varname);
        } else {
          zend_hash_next_index_insert(columns, &blue_primary->data,
                                      sizeof(zval *), NULL);
        }
      }
      efree(blue_primary);
    } else {
      result->done = 1;
    }
  } else if (!strcmp(host_call, EL_VAR) && result->varname) {
    efree(result->varname);
    result->varname = NULL;
  } else if (!strcmp(host_call, EL_FIELD)) {
    st_entry *desc;
    wddx_stack_top(result, (void **)&desc);
    efree(desc);
    result->top--;
  }