* / static void php_wddx_push_element(void *fmt, const XML_Char *str_start,
                                      const XML_Char **ses) {
  st_entry ent;
  wddx_stack *rec = (wddx_stack *)fmt;
  if (!strcmp(str_start, EL_PACKET)) {
    int i;
    if (ses)
      for (i = 0; ses[i]; i++) {
        if (!strcmp(ses[i], EL_VERSION)) { /* nothing for now */
        }
      }
  } else if (!strcmp(str_start, EL_STRING)) {
    ent.planes = ST_STRING;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.e);
    INIT_PZVAL(ent.e);
    Z_TYPE_P(ent.e) = IS_STRING;
    Z_STRVAL_P(ent.e) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(ent.e) = 0;
    wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
  } else if (!strcmp(str_start, EL_BINARY)) {
    ent.planes = ST_BINARY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.e);
    INIT_PZVAL(ent.e);
    Z_TYPE_P(ent.e) = IS_STRING;
    Z_STRVAL_P(ent.e) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(ent.e) = 0;
    wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
  } else if (!strcmp(str_start, EL_CHAR)) {
    int i;
    if (ses)
      for (i = 0; ses[i]; i++) {
        if (!strcmp(ses[i], EL_CHAR_CODE) && ses[i + 1] && ses[i + 1][0]) {
          char tmp_buf[2];
          snprintf(tmp_buf, sizeof(tmp_buf), "%c",
                   (char)strtol(ses[i + 1], NULL, 16));
          php_wddx_process_data(fmt, tmp_buf, strlen(tmp_buf));
          break;
        }
      }
  } else if (!strcmp(str_start, EL_NUMBER)) {
    ent.planes = ST_NUMBER;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.e);
    INIT_PZVAL(ent.e);
    Z_TYPE_P(ent.e) = IS_LONG;
    Z_LVAL_P(ent.e) = 0;
    wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
  } else if (!strcmp(str_start, EL_BOOLEAN)) {
    int i;
    if (ses)
      for (i = 0; ses[i]; i++) {
        if (!strcmp(ses[i], EL_VALUE) && ses[i + 1] && ses[i + 1][0]) {
          ent.planes = ST_BOOLEAN;
          SET_STACK_VARNAME;
          ALLOC_ZVAL(ent.e);
          INIT_PZVAL(ent.e);
          Z_TYPE_P(ent.e) = IS_BOOL;
          wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
          php_wddx_process_data(fmt, ses[i + 1], strlen(ses[i + 1]));
          break;
        }
      }
  } else if (!strcmp(str_start, EL_NULL)) {
    ent.planes = ST_NULL;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.e);
    INIT_PZVAL(ent.e);
    ZVAL_NULL(ent.e);
    wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
  } else if (!strcmp(str_start, EL_ARRAY)) {
    ent.planes = ST_ARRAY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.e);
    array_init(ent.e);
    INIT_PZVAL(ent.e);
    wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
  } else if (!strcmp(str_start, EL_STRUCT)) {
    ent.planes = ST_STRUCT;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.e);
    array_init(ent.e);
    INIT_PZVAL(ent.e);
    wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
  } else if (!strcmp(str_start, EL_VAR)) {
    int i;
    if (ses)
      for (i = 0; ses[i]; i++) {
        if (!strcmp(ses[i], EL_NAME) && ses[i + 1] && ses[i + 1][0]) {
          if (rec->bytes)
            efree(rec->bytes);
          rec->bytes = estrdup(ses[i + 1]);
          break;
        }
      }
  } else if (!strcmp(str_start, EL_RECORDSET)) {
    int i;
    ent.planes = ST_RECORDSET;
    SET_STACK_VARNAME;
    MAKE_STD_ZVAL(ent.e);
    array_init(ent.e);
    if (ses)
      for (i = 0; ses[i]; i++) {
        if (!strcmp(ses[i], "fieldNames") && ses[i + 1] && ses[i + 1][0]) {
          zval *tmp;
          char *quantum;
          char *p1, *p2, *endp;
          i++;
          endp = (char *)ses[i] + strlen(ses[i]);
          p1 = (char *)ses[i];
          while ((p2 = php_memnstr(p1, ",", sizeof(",") - 1, endp)) != NULL) {
            quantum = estrndup(p1, p2 - p1);
            MAKE_STD_ZVAL(tmp);
            array_init(tmp);
            add_assoc_zval_ex(ent.e, quantum, p2 - p1 + 1, tmp);
            p1 = p2 + sizeof(",") - 1;
            efree(quantum);
          }
          if (p1 <= endp) {
            MAKE_STD_ZVAL(tmp);
            array_init(tmp);
            add_assoc_zval_ex(ent.e, p1, endp - p1 + 1, tmp);
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
  } else if (!strcmp(str_start, EL_FIELD)) {
    int i;
    st_entry ent;
    ent.planes = ST_FIELD;
    ent.bytes = NULL;
    ent.e = NULL;
    if (ses)
      for (i = 0; ses[i]; i++) {
        if (!strcmp(ses[i], EL_NAME) && ses[i + 1] && ses[i + 1][0]) {
          st_entry *recordset;
          zval **unknown3;
          if (wddx_stack_top(rec, (void **)&recordset) == SUCCESS &&
              recordset->planes == ST_RECORDSET &&
              zend_hash_find(Z_ARRVAL_P(recordset->e), (char *)ses[i + 1],
                             strlen(ses[i + 1]) + 1,
                             (void **)&unknown3) == SUCCESS) {
            ent.e = *unknown3;
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
  } else if (!strcmp(str_start, EL_DATETIME)) {
    ent.planes = ST_DATETIME;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(ent.e);
    INIT_PZVAL(ent.e);
    Z_TYPE_P(ent.e) = IS_LONG;
    wddx_stack_push((wddx_stack *)rec, &ent, sizeof(st_entry));
  }