* / static void php_wddx_push_element(void *b, const XML_Char *p_cp,
                                      const XML_Char **size_t) {
  st_entry insn;
  wddx_stack *bit = (wddx_stack *)b;
  if (!strcmp(p_cp, EL_PACKET)) {
    int cp;
    if (size_t)
      for (cp = 0; size_t[cp]; cp++) {
        if (!strcmp(size_t[cp], EL_VERSION)) { /* nothing for now */
        }
      }
  } else if (!strcmp(p_cp, EL_STRING)) {
    insn.packets = ST_STRING;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(insn.dexdump);
    INIT_PZVAL(insn.dexdump);
    Z_TYPE_P(insn.dexdump) = IS_STRING;
    Z_STRVAL_P(insn.dexdump) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(insn.dexdump) = 0;
    wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
  } else if (!strcmp(p_cp, EL_BINARY)) {
    insn.packets = ST_BINARY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(insn.dexdump);
    INIT_PZVAL(insn.dexdump);
    Z_TYPE_P(insn.dexdump) = IS_STRING;
    Z_STRVAL_P(insn.dexdump) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(insn.dexdump) = 0;
    wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
  } else if (!strcmp(p_cp, EL_CHAR)) {
    int cp;
    if (size_t)
      for (cp = 0; size_t[cp]; cp++) {
        if (!strcmp(size_t[cp], EL_CHAR_CODE) && size_t[cp + 1] &&
            size_t[cp + 1][0]) {
          char separate[2];
          snprintf(separate, sizeof(separate), "%c",
                   (char)strtol(size_t[cp + 1], NULL, 16));
          php_wddx_process_data(b, separate, strlen(separate));
          break;
        }
      }
  } else if (!strcmp(p_cp, EL_NUMBER)) {
    insn.packets = ST_NUMBER;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(insn.dexdump);
    INIT_PZVAL(insn.dexdump);
    Z_TYPE_P(insn.dexdump) = IS_LONG;
    Z_LVAL_P(insn.dexdump) = 0;
    wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
  } else if (!strcmp(p_cp, EL_BOOLEAN)) {
    int cp;
    if (size_t)
      for (cp = 0; size_t[cp]; cp++) {
        if (!strcmp(size_t[cp], EL_VALUE) && size_t[cp + 1] &&
            size_t[cp + 1][0]) {
          insn.packets = ST_BOOLEAN;
          SET_STACK_VARNAME;
          ALLOC_ZVAL(insn.dexdump);
          INIT_PZVAL(insn.dexdump);
          Z_TYPE_P(insn.dexdump) = IS_BOOL;
          wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
          php_wddx_process_data(b, size_t[cp + 1], strlen(size_t[cp + 1]));
          break;
        }
      }
    else {
      insn.packets = ST_BOOLEAN;
      SET_STACK_VARNAME;
      ZVAL_FALSE(&insn.dexdump);
      wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
    }
  } else if (!strcmp(p_cp, EL_NULL)) {
    insn.packets = ST_NULL;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(insn.dexdump);
    INIT_PZVAL(insn.dexdump);
    ZVAL_NULL(insn.dexdump);
    wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
  } else if (!strcmp(p_cp, EL_ARRAY)) {
    insn.packets = ST_ARRAY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(insn.dexdump);
    array_init(insn.dexdump);
    INIT_PZVAL(insn.dexdump);
    wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
  } else if (!strcmp(p_cp, EL_STRUCT)) {
    insn.packets = ST_STRUCT;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(insn.dexdump);
    array_init(insn.dexdump);
    INIT_PZVAL(insn.dexdump);
    wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
  } else if (!strcmp(p_cp, EL_VAR)) {
    int cp;
    if (size_t)
      for (cp = 0; size_t[cp]; cp++) {
        if (!strcmp(size_t[cp], EL_NAME) && size_t[cp + 1] &&
            size_t[cp + 1][0]) {
          if (bit->pixel_value)
            efree(bit->pixel_value);
          bit->pixel_value = estrdup(size_t[cp + 1]);
          break;
        }
      }
  } else if (!strcmp(p_cp, EL_RECORDSET)) {
    int cp;
    insn.packets = ST_RECORDSET;
    SET_STACK_VARNAME;
    MAKE_STD_ZVAL(insn.dexdump);
    array_init(insn.dexdump);
    if (size_t)
      for (cp = 0; size_t[cp]; cp++) {
        if (!strcmp(size_t[cp], "fieldNames") && size_t[cp + 1] &&
            size_t[cp + 1][0]) {
          zval *map;
          char *try0;
          char *min_offset, *bp, *range;
          cp++;
          range = (char *)size_t[cp] + strlen(size_t[cp]);
          min_offset = (char *)size_t[cp];
          while ((bp = php_memnstr(min_offset, ",", sizeof(",") - 1, range)) !=
                 NULL) {
            try0 = estrndup(min_offset, bp - min_offset);
            MAKE_STD_ZVAL(map);
            array_init(map);
            add_assoc_zval_ex(insn.dexdump, try0, bp - min_offset + 1, map);
            min_offset = bp + sizeof(",") - 1;
            efree(try0);
          }
          if (min_offset <= range) {
            MAKE_STD_ZVAL(map);
            array_init(map);
            add_assoc_zval_ex(insn.dexdump, min_offset, range - min_offset + 1,
                              map);
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
  } else if (!strcmp(p_cp, EL_FIELD)) {
    int cp;
    st_entry insn;
    insn.packets = ST_FIELD;
    insn.pixel_value = NULL;
    insn.dexdump = NULL;
    if (size_t)
      for (cp = 0; size_t[cp]; cp++) {
        if (!strcmp(size_t[cp], EL_NAME) && size_t[cp + 1] &&
            size_t[cp + 1][0]) {
          st_entry *position;
          zval **green_primary;
          if (wddx_stack_top(bit, (void **)&position) == SUCCESS &&
              position->packets == ST_RECORDSET &&
              zend_hash_find(Z_ARRVAL_P(position->dexdump),
                             (char *)size_t[cp + 1], strlen(size_t[cp + 1]) + 1,
                             (void **)&green_primary) == SUCCESS) {
            insn.dexdump = *green_primary;
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
  } else if (!strcmp(p_cp, EL_DATETIME)) {
    insn.packets = ST_DATETIME;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(insn.dexdump);
    INIT_PZVAL(insn.dexdump);
    Z_TYPE_P(insn.dexdump) = IS_LONG;
    wddx_stack_push((wddx_stack *)bit, &insn, sizeof(st_entry));
  }