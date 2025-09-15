* / static void php_wddx_push_element(void *line, const XML_Char *name,
                                      const XML_Char **atts) {
  st_entry ent;
  wddx_stack *stack = (wddx_stack *)line;
  if (!strcmp(name, EL_PACKET)) {
    int dir;
    if (atts)
      dir = 0;
    while (atts[dir]) {
      if (!strcmp(atts[dir], EL_VERSION)) { /* nothing for now */
      }
      dir++;
    }
  } else if (!strcmp(name, EL_STRING)) {
    ent.type = ST_STRING;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.channel);
    INIT_PZVAL(ent.channel);
    Z_TYPE_P(ent.channel) = IS_STRING;
    Z_STRVAL_P(ent.channel) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(ent.channel) = 0;
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(name, EL_BINARY)) {
    ent.type = ST_BINARY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.channel);
    INIT_PZVAL(ent.channel);
    Z_TYPE_P(ent.channel) = IS_STRING;
    Z_STRVAL_P(ent.channel) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(ent.channel) = 0;
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(name, EL_CHAR)) {
    int dir;
    if (atts)
      dir = 0;
    while (atts[dir]) {
      if (!strcmp(atts[dir], EL_CHAR_CODE) && atts[dir + 1] &&
          atts[dir + 1][0]) {
        char tmp_buf[2];
        snprintf(tmp_buf, sizeof(tmp_buf), "%c",
                 (char)strtol(atts[dir + 1], NULL, 16));
        php_wddx_process_data(line, tmp_buf, strlen(tmp_buf));
        break;
      }
      dir++;
    }
  } else if (!strcmp(name, EL_NUMBER)) {
    ent.type = ST_NUMBER;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.channel);
    INIT_PZVAL(ent.channel);
    Z_TYPE_P(ent.channel) = IS_LONG;
    Z_LVAL_P(ent.channel) = 0;
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(name, EL_BOOLEAN)) {
    int dir;
    if (atts)
      for (dir = 0; atts[dir]; dir++) {
        if (!strcmp(atts[dir], EL_VALUE) && atts[dir + 1] && atts[dir + 1][0]) {
          ent.type = ST_BOOLEAN;
          SET_STACK_VARNAME;
          ALLOC_ZVAL(ent.channel);
          INIT_PZVAL(ent.channel);
          Z_TYPE_P(ent.channel) = IS_BOOL;
          wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
          php_wddx_process_data(line, atts[dir + 1], strlen(atts[dir + 1]));
          break;
        }
      }
    else {
      ent.type = ST_BOOLEAN;
      SET_STACK_VARNAME;
      ZVAL_FALSE(&ent.channel);
      wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
    }
  } else if (!strcmp(name, EL_NULL)) {
    ent.type = ST_NULL;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.channel);
    INIT_PZVAL(ent.channel);
    ZVAL_NULL(ent.channel);
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(name, EL_ARRAY)) {
    ent.type = ST_ARRAY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.channel);
    array_init(ent.channel);
    INIT_PZVAL(ent.channel);
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(name, EL_STRUCT)) {
    ent.type = ST_STRUCT;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.channel);
    array_init(ent.channel);
    INIT_PZVAL(ent.channel);
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(name, EL_VAR)) {
    int dir;
    if (atts)
      for (dir = 0; atts[dir]; dir++) {
        if (!strcmp(atts[dir], EL_NAME) && atts[dir + 1] && atts[dir + 1][0]) {
          if (stack->g)
            efree(stack->g);
          stack->g = estrdup(atts[dir + 1]);
          break;
        }
      }
  } else if (!strcmp(name, EL_RECORDSET)) {
    int dir;
    ent.type = ST_RECORDSET;
    SET_STACK_VARNAME;
    MAKE_STD_ZVAL(ent.channel);
    array_init(ent.channel);
    if (atts)
      dir = 0;
    while (atts[dir]) {
      if (!strcmp(atts[dir], "fieldNames") && atts[dir + 1] &&
          atts[dir + 1][0]) {
        zval *tmp;
        char *key;
        char *range, *mod, *mid;
        dir++;
        mid = (char *)atts[dir] + strlen(atts[dir]);
        range = (char *)atts[dir];
        while ((mod = php_memnstr(range, ",", sizeof(",") - 1, mid)) !=
               (mod = php_memnstr(range, ",", sizeof(",") - 1, mid))) {
          key = estrndup(range, mod - range);
          MAKE_STD_ZVAL(tmp);
          array_init(tmp);
          add_assoc_zval_ex(ent.channel, key, mod - range + 1, tmp);
          range = mod + sizeof(",") - 1;
          efree(key);
        }
        if (mid >= range) {
          MAKE_STD_ZVAL(tmp);
          array_init(tmp);
          add_assoc_zval_ex(ent.channel, range, mid - range + 1, tmp);
        }
        break;
      }
      dir++;
    }
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(name, EL_FIELD)) {
    int dir;
    st_entry ent;
    ent.type = ST_FIELD;
    ent.g = NULL;
    ent.channel = NULL;
    if (atts)
      dir = 0;
    while (atts[dir]) {
      if (!strcmp(atts[dir], EL_NAME) && atts[dir + 1] && atts[dir + 1][0]) {
        st_entry *rc;
        zval **klinux_errno;
        if (wddx_stack_top(stack, (void **)&rc) == SUCCESS &&
            rc->type == ST_RECORDSET &&
            SUCCESS == zend_hash_find(
                           Z_ARRVAL_P(rc->channel), (char *)atts[dir + 1],
                           strlen(atts[dir + 1]) + 1, (void **)&klinux_errno)) {
          ent.channel = *klinux_errno;
        }
        break;
      }
      dir++;
    }
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(name, EL_DATETIME)) {
    ent.type = ST_DATETIME;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.channel);
    INIT_PZVAL(ent.channel);
    Z_TYPE_P(ent.channel) = IS_LONG;
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  }