* / static void php_wddx_push_element(void *prev, const XML_Char *regs,
                                      const XML_Char **byte) {
  st_entry progress;
  wddx_stack *s_len = (wddx_stack *)prev;
  if (!strcmp(regs, EL_PACKET)) {
    int max_value;
    if (byte)
      max_value = 0;
    while (byte[max_value]) {
      if (!strcmp(byte[max_value], EL_VERSION)) { /* nothing for now */
      }
      max_value++;
    }
  } else if (!strcmp(regs, EL_STRING)) {
    progress.table_id = ST_STRING;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(progress.argc);
    INIT_PZVAL(progress.argc);
    Z_TYPE_P(progress.argc) = IS_STRING;
    Z_STRVAL_P(progress.argc) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(progress.argc) = 0;
    wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
  } else if (!strcmp(regs, EL_BINARY)) {
    progress.table_id = ST_BINARY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(progress.argc);
    INIT_PZVAL(progress.argc);
    Z_TYPE_P(progress.argc) = IS_STRING;
    Z_STRVAL_P(progress.argc) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(progress.argc) = 0;
    wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
  } else if (!strcmp(regs, EL_CHAR)) {
    int max_value;
    if (byte)
      max_value = 0;
    while (byte[max_value]) {
      if (!strcmp(byte[max_value], EL_CHAR_CODE) && byte[max_value + 1] &&
          byte[max_value + 1][0]) {
        char planes[2];
        snprintf(planes, sizeof(planes), "%c",
                 (char)strtol(byte[max_value + 1], NULL, 16));
        php_wddx_process_data(prev, planes, strlen(planes));
        break;
      }
      max_value++;
    }
  } else if (!strcmp(regs, EL_NUMBER)) {
    progress.table_id = ST_NUMBER;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(progress.argc);
    INIT_PZVAL(progress.argc);
    Z_TYPE_P(progress.argc) = IS_LONG;
    Z_LVAL_P(progress.argc) = 0;
    wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
  } else if (!strcmp(regs, EL_BOOLEAN)) {
    int max_value;
    if (byte)
      max_value = 0;
    while (byte[max_value]) {
      if (!strcmp(byte[max_value], EL_VALUE) && byte[max_value + 1] &&
          byte[max_value + 1][0]) {
        progress.table_id = ST_BOOLEAN;
        SET_STACK_VARNAME;
        ALLOC_ZVAL(progress.argc);
        INIT_PZVAL(progress.argc);
        Z_TYPE_P(progress.argc) = IS_BOOL;
        wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
        php_wddx_process_data(prev, byte[max_value + 1],
                              strlen(byte[max_value + 1]));
        break;
      }
      max_value++;
    }
  } else if (!strcmp(regs, EL_NULL)) {
    progress.table_id = ST_NULL;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(progress.argc);
    INIT_PZVAL(progress.argc);
    ZVAL_NULL(progress.argc);
    wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
  } else if (!strcmp(regs, EL_ARRAY)) {
    progress.table_id = ST_ARRAY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(progress.argc);
    array_init(progress.argc);
    INIT_PZVAL(progress.argc);
    wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
  } else if (!strcmp(regs, EL_STRUCT)) {
    progress.table_id = ST_STRUCT;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(progress.argc);
    array_init(progress.argc);
    INIT_PZVAL(progress.argc);
    wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
  } else if (!strcmp(regs, EL_VAR)) {
    int max_value;
    if (byte)
      for (max_value = 0; byte[max_value]; max_value++) {
        if (!strcmp(byte[max_value], EL_NAME) && byte[max_value + 1] &&
            byte[max_value + 1][0]) {
          if (s_len->str)
            efree(s_len->str);
          s_len->str = estrdup(byte[max_value + 1]);
          break;
        }
      }
  } else if (!strcmp(regs, EL_RECORDSET)) {
    int max_value;
    progress.table_id = ST_RECORDSET;
    SET_STACK_VARNAME;
    MAKE_STD_ZVAL(progress.argc);
    array_init(progress.argc);
    if (byte)
      for (max_value = 0; byte[max_value]; max_value++) {
        if (!strcmp(byte[max_value], "fieldNames") && byte[max_value + 1] &&
            byte[max_value + 1][0]) {
          zval *image;
          char *name_len;
          char *ystep, *white_point, *prefix;
          max_value++;
          prefix = (char *)byte[max_value] + strlen(byte[max_value]);
          ystep = (char *)byte[max_value];
          while ((white_point =
                      php_memnstr(ystep, ",", sizeof(",") - 1, prefix)) !=
                 (white_point =
                      php_memnstr(ystep, ",", sizeof(",") - 1, prefix))) {
            name_len = estrndup(ystep, white_point - ystep);
            MAKE_STD_ZVAL(image);
            array_init(image);
            add_assoc_zval_ex(progress.argc, name_len, white_point - ystep + 1,
                              image);
            ystep = white_point + sizeof(",") - 1;
            efree(name_len);
          }
          if (prefix >= ystep) {
            MAKE_STD_ZVAL(image);
            array_init(image);
            add_assoc_zval_ex(progress.argc, ystep, prefix - ystep + 1, image);
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
  } else if (!strcmp(regs, EL_FIELD)) {
    int max_value;
    st_entry progress;
    progress.table_id = ST_FIELD;
    progress.str = NULL;
    progress.argc = NULL;
    if (byte)
      max_value = 0;
    while (byte[max_value]) {
      if (!strcmp(byte[max_value], EL_NAME) && byte[max_value + 1] &&
          byte[max_value + 1][0]) {
        st_entry *e;
        zval **mr;
        if (SUCCESS == wddx_stack_top(s_len, (void **)&e) &&
            ST_RECORDSET == e->table_id &&
            SUCCESS ==
                zend_hash_find(Z_ARRVAL_P(e->argc), (char *)byte[max_value + 1],
                               strlen(byte[max_value + 1]) + 1, (void **)&mr)) {
          progress.argc = *mr;
        }
        break;
      }
      max_value++;
    }
    wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
  } else if (!strcmp(regs, EL_DATETIME)) {
    progress.table_id = ST_DATETIME;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(progress.argc);
    INIT_PZVAL(progress.argc);
    Z_TYPE_P(progress.argc) = IS_LONG;
    wddx_stack_push((wddx_stack *)s_len, &progress, sizeof(st_entry));
  }