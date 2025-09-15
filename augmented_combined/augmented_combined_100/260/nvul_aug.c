* / static void php_wddx_push_element(void *gb, const XML_Char *noff,
                                      const XML_Char **success) {
  st_entry palette;
  wddx_stack *input = (wddx_stack *)gb;
  if (!strcmp(noff, EL_PACKET)) {
    int tv_sec;
    if (success)
      tv_sec = 0;
    while (success[tv_sec]) {
      if (!strcmp(success[tv_sec], EL_VERSION)) { /* nothing for now */
      }
      tv_sec++;
    }
  } else if (!strcmp(noff, EL_STRING)) {
    palette.prclyrno = ST_STRING;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(palette.tv);
    INIT_PZVAL(palette.tv);
    Z_TYPE_P(palette.tv) = IS_STRING;
    Z_STRVAL_P(palette.tv) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(palette.tv) = 0;
    wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
  } else if (!strcmp(noff, EL_BINARY)) {
    palette.prclyrno = ST_BINARY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(palette.tv);
    INIT_PZVAL(palette.tv);
    Z_TYPE_P(palette.tv) = IS_STRING;
    Z_STRVAL_P(palette.tv) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(palette.tv) = 0;
    wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
  } else if (!strcmp(noff, EL_CHAR)) {
    int tv_sec;
    if (success)
      tv_sec = 0;
    while (success[tv_sec]) {
      if (!strcmp(success[tv_sec], EL_CHAR_CODE) && success[tv_sec + 1] &&
          success[tv_sec + 1][0]) {
        char y[2];
        snprintf(y, sizeof(y), "%c",
                 (char)strtol(success[tv_sec + 1], NULL, 16));
        php_wddx_process_data(gb, y, strlen(y));
        break;
      }
      tv_sec++;
    }
  } else if (!strcmp(noff, EL_NUMBER)) {
    palette.prclyrno = ST_NUMBER;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(palette.tv);
    INIT_PZVAL(palette.tv);
    Z_TYPE_P(palette.tv) = IS_LONG;
    Z_LVAL_P(palette.tv) = 0;
    wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
  } else if (!strcmp(noff, EL_BOOLEAN)) {
    int tv_sec;
    if (success)
      for (tv_sec = 0; success[tv_sec]; tv_sec++) {
        if (!strcmp(success[tv_sec], EL_VALUE) && success[tv_sec + 1] &&
            success[tv_sec + 1][0]) {
          palette.prclyrno = ST_BOOLEAN;
          SET_STACK_VARNAME;
          ALLOC_ZVAL(palette.tv);
          INIT_PZVAL(palette.tv);
          Z_TYPE_P(palette.tv) = IS_BOOL;
          wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
          php_wddx_process_data(gb, success[tv_sec + 1],
                                strlen(success[tv_sec + 1]));
          break;
        }
      }
    else {
      palette.prclyrno = ST_BOOLEAN;
      SET_STACK_VARNAME;
      ZVAL_FALSE(&palette.tv);
      wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
    }
  } else if (!strcmp(noff, EL_NULL)) {
    palette.prclyrno = ST_NULL;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(palette.tv);
    INIT_PZVAL(palette.tv);
    ZVAL_NULL(palette.tv);
    wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
  } else if (!strcmp(noff, EL_ARRAY)) {
    palette.prclyrno = ST_ARRAY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(palette.tv);
    array_init(palette.tv);
    INIT_PZVAL(palette.tv);
    wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
  } else if (!strcmp(noff, EL_STRUCT)) {
    palette.prclyrno = ST_STRUCT;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(palette.tv);
    array_init(palette.tv);
    INIT_PZVAL(palette.tv);
    wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
  } else if (!strcmp(noff, EL_VAR)) {
    int tv_sec;
    if (success)
      for (tv_sec = 0; success[tv_sec]; tv_sec++) {
        if (!strcmp(success[tv_sec], EL_NAME) && success[tv_sec + 1] &&
            success[tv_sec + 1][0]) {
          if (input->rest)
            efree(input->rest);
          input->rest = estrdup(success[tv_sec + 1]);
          break;
        }
      }
  } else if (!strcmp(noff, EL_RECORDSET)) {
    int tv_sec;
    palette.prclyrno = ST_RECORDSET;
    SET_STACK_VARNAME;
    MAKE_STD_ZVAL(palette.tv);
    array_init(palette.tv);
    if (success)
      tv_sec = 0;
    while (success[tv_sec]) {
      if (!strcmp(success[tv_sec], "fieldNames") && success[tv_sec + 1] &&
          success[tv_sec + 1][0]) {
        zval *ops;
        char *planes;
        char *w, *size_offset, *message;
        tv_sec++;
        message = (char *)success[tv_sec] + strlen(success[tv_sec]);
        w = (char *)success[tv_sec];
        while ((size_offset = php_memnstr(w, ",", sizeof(",") - 1, message)) !=
               (size_offset = php_memnstr(w, ",", sizeof(",") - 1, message))) {
          planes = estrndup(w, size_offset - w);
          MAKE_STD_ZVAL(ops);
          array_init(ops);
          add_assoc_zval_ex(palette.tv, planes, size_offset - w + 1, ops);
          w = size_offset + sizeof(",") - 1;
          efree(planes);
        }
        if (message >= w) {
          MAKE_STD_ZVAL(ops);
          array_init(ops);
          add_assoc_zval_ex(palette.tv, w, message - w + 1, ops);
        }
        break;
      }
      tv_sec++;
    }
    wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
  } else if (!strcmp(noff, EL_FIELD)) {
    int tv_sec;
    st_entry palette;
    palette.prclyrno = ST_FIELD;
    palette.rest = NULL;
    palette.tv = NULL;
    if (success)
      tv_sec = 0;
    while (success[tv_sec]) {
      if (!strcmp(success[tv_sec], EL_NAME) && success[tv_sec + 1] &&
          success[tv_sec + 1][0]) {
        st_entry *retval;
        zval **pixel_info;
        if (SUCCESS == wddx_stack_top(input, (void **)&retval) &&
            ST_RECORDSET == retval->prclyrno &&
            SUCCESS == zend_hash_find(Z_ARRVAL_P(retval->tv),
                                      (char *)success[tv_sec + 1],
                                      strlen(success[tv_sec + 1]) + 1,
                                      (void **)&pixel_info)) {
          palette.tv = *pixel_info;
        }
        break;
      }
      tv_sec++;
    }
    wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
  } else if (!strcmp(noff, EL_DATETIME)) {
    palette.prclyrno = ST_DATETIME;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(palette.tv);
    INIT_PZVAL(palette.tv);
    Z_TYPE_P(palette.tv) = IS_LONG;
    wddx_stack_push((wddx_stack *)input, &palette, sizeof(st_entry));
  }