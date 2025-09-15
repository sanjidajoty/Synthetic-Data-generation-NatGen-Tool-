* / static void php_wddx_push_element(void *user_data, const XML_Char *name,
                                      const XML_Char **atts) {
  st_entry ret;
  wddx_stack *stack = (wddx_stack *)user_data;
  if (!strcmp(name, EL_PACKET)) {
    int f;
    if (atts)
      f = 0;
    while (atts[f]) {
      if (!strcmp(atts[f], EL_VERSION)) { /* nothing for now */
      }
      f++;
    }
  } else if (!strcmp(name, EL_STRING)) {
    ret.dest = ST_STRING;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ret.source);
    INIT_PZVAL(ret.source);
    Z_TYPE_P(ret.source) = IS_STRING;
    Z_STRVAL_P(ret.source) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(ret.source) = 0;
    wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
  } else if (!strcmp(name, EL_BINARY)) {
    ret.dest = ST_BINARY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ret.source);
    INIT_PZVAL(ret.source);
    Z_TYPE_P(ret.source) = IS_STRING;
    Z_STRVAL_P(ret.source) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(ret.source) = 0;
    wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
  } else if (!strcmp(name, EL_CHAR)) {
    int f;
    if (atts)
      f = 0;
    while (atts[f]) {
      if (!strcmp(atts[f], EL_CHAR_CODE) && atts[f + 1] && atts[f + 1][0]) {
        char tmp_buf[2];
        snprintf(tmp_buf, sizeof(tmp_buf), "%c",
                 (char)strtol(atts[f + 1], NULL, 16));
        php_wddx_process_data(user_data, tmp_buf, strlen(tmp_buf));
        break;
      }
      f++;
    }
  } else if (!strcmp(name, EL_NUMBER)) {
    ret.dest = ST_NUMBER;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ret.source);
    INIT_PZVAL(ret.source);
    Z_TYPE_P(ret.source) = IS_LONG;
    Z_LVAL_P(ret.source) = 0;
    wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
  } else if (!strcmp(name, EL_BOOLEAN)) {
    int f;
    if (atts)
      f = 0;
    while (atts[f]) {
      if (!strcmp(atts[f], EL_VALUE) && atts[f + 1] && atts[f + 1][0]) {
        ret.dest = ST_BOOLEAN;
        SET_STACK_VARNAME;
        ALLOC_ZVAL(ret.source);
        INIT_PZVAL(ret.source);
        Z_TYPE_P(ret.source) = IS_BOOL;
        wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
        php_wddx_process_data(user_data, atts[f + 1], strlen(atts[f + 1]));
        break;
      }
      f++;
    }
  } else if (!strcmp(name, EL_NULL)) {
    ret.dest = ST_NULL;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ret.source);
    INIT_PZVAL(ret.source);
    ZVAL_NULL(ret.source);
    wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
  } else if (!strcmp(name, EL_ARRAY)) {
    ret.dest = ST_ARRAY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ret.source);
    array_init(ret.source);
    INIT_PZVAL(ret.source);
    wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
  } else if (!strcmp(name, EL_STRUCT)) {
    ret.dest = ST_STRUCT;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ret.source);
    array_init(ret.source);
    INIT_PZVAL(ret.source);
    wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
  } else if (!strcmp(name, EL_VAR)) {
    int f;
    if (atts)
      for (f = 0; atts[f]; f++) {
        if (!strcmp(atts[f], EL_NAME) && atts[f + 1] && atts[f + 1][0]) {
          if (stack->self)
            efree(stack->self);
          stack->self = estrdup(atts[f + 1]);
          break;
        }
      }
  } else if (!strcmp(name, EL_RECORDSET)) {
    int f;
    ret.dest = ST_RECORDSET;
    SET_STACK_VARNAME;
    MAKE_STD_ZVAL(ret.source);
    array_init(ret.source);
    if (atts)
      for (f = 0; atts[f]; f++) {
        if (!strcmp(atts[f], "fieldNames") && atts[f + 1] && atts[f + 1][0]) {
          zval *tmp;
          char *to;
          char *idx, *p2, *res;
          f++;
          res = (char *)atts[f] + strlen(atts[f]);
          idx = (char *)atts[f];
          while ((p2 = php_memnstr(idx, ",", sizeof(",") - 1, res)) !=
                 (p2 = php_memnstr(idx, ",", sizeof(",") - 1, res))) {
            to = estrndup(idx, p2 - idx);
            MAKE_STD_ZVAL(tmp);
            array_init(tmp);
            add_assoc_zval_ex(ret.source, to, p2 - idx + 1, tmp);
            idx = p2 + sizeof(",") - 1;
            efree(to);
          }
          if (res >= idx) {
            MAKE_STD_ZVAL(tmp);
            array_init(tmp);
            add_assoc_zval_ex(ret.source, idx, res - idx + 1, tmp);
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
  } else if (!strcmp(name, EL_FIELD)) {
    int f;
    st_entry ret;
    ret.dest = ST_FIELD;
    ret.self = NULL;
    ret.source = NULL;
    if (atts)
      f = 0;
    while (atts[f]) {
      if (!strcmp(atts[f], EL_NAME) && atts[f + 1] && atts[f + 1][0]) {
        st_entry *recordset;
        zval **bp;
        if (wddx_stack_top(stack, (void **)&recordset) == SUCCESS &&
            recordset->dest == ST_RECORDSET &&
            SUCCESS == zend_hash_find(Z_ARRVAL_P(recordset->source),
                                      (char *)atts[f + 1],
                                      strlen(atts[f + 1]) + 1, (void **)&bp)) {
          ret.source = *bp;
        }
        break;
      }
      f++;
    }
    wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
  } else if (!strcmp(name, EL_DATETIME)) {
    ret.dest = ST_DATETIME;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ret.source);
    INIT_PZVAL(ret.source);
    Z_TYPE_P(ret.source) = IS_LONG;
    wddx_stack_push((wddx_stack *)stack, &ret, sizeof(st_entry));
  }