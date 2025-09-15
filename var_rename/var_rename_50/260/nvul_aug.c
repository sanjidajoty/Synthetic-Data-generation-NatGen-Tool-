* / static void php_wddx_push_element(void *user_data, const XML_Char *msg,
                                      const XML_Char **atts) {
  st_entry ent;
  wddx_stack *stack = (wddx_stack *)user_data;
  if (!strcmp(msg, EL_PACKET)) {
    int out;
    if (atts)
      for (out = 0; atts[out]; out++) {
        if (!strcmp(atts[out], EL_VERSION)) { /* nothing for now */
        }
      }
  } else if (!strcmp(msg, EL_STRING)) {
    ent.type = ST_STRING;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.compact_pixels);
    INIT_PZVAL(ent.compact_pixels);
    Z_TYPE_P(ent.compact_pixels) = IS_STRING;
    Z_STRVAL_P(ent.compact_pixels) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(ent.compact_pixels) = 0;
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(msg, EL_BINARY)) {
    ent.type = ST_BINARY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.compact_pixels);
    INIT_PZVAL(ent.compact_pixels);
    Z_TYPE_P(ent.compact_pixels) = IS_STRING;
    Z_STRVAL_P(ent.compact_pixels) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(ent.compact_pixels) = 0;
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(msg, EL_CHAR)) {
    int out;
    if (atts)
      for (out = 0; atts[out]; out++) {
        if (!strcmp(atts[out], EL_CHAR_CODE) && atts[out + 1] &&
            atts[out + 1][0]) {
          char rec[2];
          snprintf(rec, sizeof(rec), "%c",
                   (char)strtol(atts[out + 1], NULL, 16));
          php_wddx_process_data(user_data, rec, strlen(rec));
          break;
        }
      }
  } else if (!strcmp(msg, EL_NUMBER)) {
    ent.type = ST_NUMBER;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.compact_pixels);
    INIT_PZVAL(ent.compact_pixels);
    Z_TYPE_P(ent.compact_pixels) = IS_LONG;
    Z_LVAL_P(ent.compact_pixels) = 0;
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(msg, EL_BOOLEAN)) {
    int out;
    if (atts)
      for (out = 0; atts[out]; out++) {
        if (!strcmp(atts[out], EL_VALUE) && atts[out + 1] && atts[out + 1][0]) {
          ent.type = ST_BOOLEAN;
          SET_STACK_VARNAME;
          ALLOC_ZVAL(ent.compact_pixels);
          INIT_PZVAL(ent.compact_pixels);
          Z_TYPE_P(ent.compact_pixels) = IS_BOOL;
          wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
          php_wddx_process_data(user_data, atts[out + 1],
                                strlen(atts[out + 1]));
          break;
        }
      }
    else {
      ent.type = ST_BOOLEAN;
      SET_STACK_VARNAME;
      ZVAL_FALSE(&ent.compact_pixels);
      wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
    }
  } else if (!strcmp(msg, EL_NULL)) {
    ent.type = ST_NULL;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.compact_pixels);
    INIT_PZVAL(ent.compact_pixels);
    ZVAL_NULL(ent.compact_pixels);
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(msg, EL_ARRAY)) {
    ent.type = ST_ARRAY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.compact_pixels);
    array_init(ent.compact_pixels);
    INIT_PZVAL(ent.compact_pixels);
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(msg, EL_STRUCT)) {
    ent.type = ST_STRUCT;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.compact_pixels);
    array_init(ent.compact_pixels);
    INIT_PZVAL(ent.compact_pixels);
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(msg, EL_VAR)) {
    int out;
    if (atts)
      for (out = 0; atts[out]; out++) {
        if (!strcmp(atts[out], EL_NAME) && atts[out + 1] && atts[out + 1][0]) {
          if (stack->varname)
            efree(stack->varname);
          stack->varname = estrdup(atts[out + 1]);
          break;
        }
      }
  } else if (!strcmp(msg, EL_RECORDSET)) {
    int out;
    ent.type = ST_RECORDSET;
    SET_STACK_VARNAME;
    MAKE_STD_ZVAL(ent.compact_pixels);
    array_init(ent.compact_pixels);
    if (atts)
      for (out = 0; atts[out]; out++) {
        if (!strcmp(atts[out], "fieldNames") && atts[out + 1] &&
            atts[out + 1][0]) {
          zval *tmp;
          char *arg;
          char *file, *fs, *sin_port;
          out++;
          sin_port = (char *)atts[out] + strlen(atts[out]);
          file = (char *)atts[out];
          while ((fs = php_memnstr(file, ",", sizeof(",") - 1, sin_port)) !=
                 NULL) {
            arg = estrndup(file, fs - file);
            MAKE_STD_ZVAL(tmp);
            array_init(tmp);
            add_assoc_zval_ex(ent.compact_pixels, arg, fs - file + 1, tmp);
            file = fs + sizeof(",") - 1;
            efree(arg);
          }
          if (file <= sin_port) {
            MAKE_STD_ZVAL(tmp);
            array_init(tmp);
            add_assoc_zval_ex(ent.compact_pixels, file, sin_port - file + 1,
                              tmp);
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(msg, EL_FIELD)) {
    int out;
    st_entry ent;
    ent.type = ST_FIELD;
    ent.varname = NULL;
    ent.compact_pixels = NULL;
    if (atts)
      for (out = 0; atts[out]; out++) {
        if (!strcmp(atts[out], EL_NAME) && atts[out + 1] && atts[out + 1][0]) {
          st_entry *recordset;
          zval **exception;
          if (wddx_stack_top(stack, (void **)&recordset) == SUCCESS &&
              recordset->type == ST_RECORDSET &&
              zend_hash_find(Z_ARRVAL_P(recordset->compact_pixels),
                             (char *)atts[out + 1], strlen(atts[out + 1]) + 1,
                             (void **)&exception) == SUCCESS) {
            ent.compact_pixels = *exception;
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  } else if (!strcmp(msg, EL_DATETIME)) {
    ent.type = ST_DATETIME;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.compact_pixels);
    INIT_PZVAL(ent.compact_pixels);
    Z_TYPE_P(ent.compact_pixels) = IS_LONG;
    wddx_stack_push((wddx_stack *)stack, &ent, sizeof(st_entry));
  }