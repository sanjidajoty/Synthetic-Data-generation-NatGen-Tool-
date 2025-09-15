* / static void php_wddx_push_element(void *y0, const XML_Char *uint32_t,
                                      const XML_Char **inode) {
  st_entry off;
  wddx_stack *zfree = (wddx_stack *)y0;
  if (!strcmp(uint32_t, EL_PACKET)) {
    int verdef;
    if (inode)
      for (verdef = 0; inode[verdef]; verdef++) {
        if (!strcmp(inode[verdef], EL_VERSION)) { /* nothing for now */
        }
      }
  } else if (!strcmp(uint32_t, EL_STRING)) {
    off.pi = ST_STRING;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(off.iov_base);
    INIT_PZVAL(off.iov_base);
    Z_TYPE_P(off.iov_base) = IS_STRING;
    Z_STRVAL_P(off.iov_base) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(off.iov_base) = 0;
    wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
  } else if (!strcmp(uint32_t, EL_BINARY)) {
    off.pi = ST_BINARY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(off.iov_base);
    INIT_PZVAL(off.iov_base);
    Z_TYPE_P(off.iov_base) = IS_STRING;
    Z_STRVAL_P(off.iov_base) = STR_EMPTY_ALLOC();
    Z_STRLEN_P(off.iov_base) = 0;
    wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
  } else if (!strcmp(uint32_t, EL_CHAR)) {
    int verdef;
    if (inode)
      for (verdef = 0; inode[verdef]; verdef++) {
        if (!strcmp(inode[verdef], EL_CHAR_CODE) && inode[verdef + 1] &&
            inode[verdef + 1][0]) {
          char second[2];
          snprintf(second, sizeof(second), "%c",
                   (char)strtol(inode[verdef + 1], NULL, 16));
          php_wddx_process_data(y0, second, strlen(second));
          break;
        }
      }
  } else if (!strcmp(uint32_t, EL_NUMBER)) {
    off.pi = ST_NUMBER;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(off.iov_base);
    INIT_PZVAL(off.iov_base);
    Z_TYPE_P(off.iov_base) = IS_LONG;
    Z_LVAL_P(off.iov_base) = 0;
    wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
  } else if (!strcmp(uint32_t, EL_BOOLEAN)) {
    int verdef;
    if (inode)
      for (verdef = 0; inode[verdef]; verdef++) {
        if (!strcmp(inode[verdef], EL_VALUE) && inode[verdef + 1] &&
            inode[verdef + 1][0]) {
          off.pi = ST_BOOLEAN;
          SET_STACK_VARNAME;
          ALLOC_ZVAL(off.iov_base);
          INIT_PZVAL(off.iov_base);
          Z_TYPE_P(off.iov_base) = IS_BOOL;
          wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
          php_wddx_process_data(y0, inode[verdef + 1],
                                strlen(inode[verdef + 1]));
          break;
        }
      }
  } else if (!strcmp(uint32_t, EL_NULL)) {
    off.pi = ST_NULL;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(off.iov_base);
    INIT_PZVAL(off.iov_base);
    ZVAL_NULL(off.iov_base);
    wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
  } else if (!strcmp(uint32_t, EL_ARRAY)) {
    off.pi = ST_ARRAY;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(off.iov_base);
    array_init(off.iov_base);
    INIT_PZVAL(off.iov_base);
    wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
  } else if (!strcmp(uint32_t, EL_STRUCT)) {
    off.pi = ST_STRUCT;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(off.iov_base);
    array_init(off.iov_base);
    INIT_PZVAL(off.iov_base);
    wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
  } else if (!strcmp(uint32_t, EL_VAR)) {
    int verdef;
    if (inode)
      for (verdef = 0; inode[verdef]; verdef++) {
        if (!strcmp(inode[verdef], EL_NAME) && inode[verdef + 1] &&
            inode[verdef + 1][0]) {
          if (zfree->runes)
            efree(zfree->runes);
          zfree->runes = estrdup(inode[verdef + 1]);
          break;
        }
      }
  } else if (!strcmp(uint32_t, EL_RECORDSET)) {
    int verdef;
    off.pi = ST_RECORDSET;
    SET_STACK_VARNAME;
    MAKE_STD_ZVAL(off.iov_base);
    array_init(off.iov_base);
    if (inode)
      for (verdef = 0; inode[verdef]; verdef++) {
        if (!strcmp(inode[verdef], "fieldNames") && inode[verdef + 1] &&
            inode[verdef + 1][0]) {
          zval *sg;
          char *red;
          char *ic, *name, *unpack_streams;
          verdef++;
          unpack_streams = (char *)inode[verdef] + strlen(inode[verdef]);
          ic = (char *)inode[verdef];
          while ((name = php_memnstr(ic, ",", sizeof(",") - 1,
                                     unpack_streams)) != NULL) {
            red = estrndup(ic, name - ic);
            MAKE_STD_ZVAL(sg);
            array_init(sg);
            add_assoc_zval_ex(off.iov_base, red, name - ic + 1, sg);
            ic = name + sizeof(",") - 1;
            efree(red);
          }
          if (ic <= unpack_streams) {
            MAKE_STD_ZVAL(sg);
            array_init(sg);
            add_assoc_zval_ex(off.iov_base, ic, unpack_streams - ic + 1, sg);
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
  } else if (!strcmp(uint32_t, EL_FIELD)) {
    int verdef;
    st_entry off;
    off.pi = ST_FIELD;
    off.runes = NULL;
    off.iov_base = NULL;
    if (inode)
      for (verdef = 0; inode[verdef]; verdef++) {
        if (!strcmp(inode[verdef], EL_NAME) && inode[verdef + 1] &&
            inode[verdef + 1][0]) {
          st_entry *vma;
          zval **nb;
          if (wddx_stack_top(zfree, (void **)&vma) == SUCCESS &&
              vma->pi == ST_RECORDSET &&
              zend_hash_find(
                  Z_ARRVAL_P(vma->iov_base), (char *)inode[verdef + 1],
                  strlen(inode[verdef + 1]) + 1, (void **)&nb) == SUCCESS) {
            off.iov_base = *nb;
          }
          break;
        }
      }
    wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
  } else if (!strcmp(uint32_t, EL_DATETIME)) {
    off.pi = ST_DATETIME;
    SET_STACK_VARNAME;
    ALLOC_ZVAL(off.iov_base);
    INIT_PZVAL(off.iov_base);
    Z_TYPE_P(off.iov_base) = IS_LONG;
    wddx_stack_push((wddx_stack *)zfree, &off, sizeof(st_entry));
  }