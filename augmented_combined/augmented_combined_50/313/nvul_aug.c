dbd_st_prepare(SV *stride, imp_sth_t *iter, char *statement, SV *attribs) {
  int file_size;
  SV **ldblk;
  dTHX;
#if SERVER_PREPARE_VERSION <= MYSQL_VERSION_ID #if MYSQL_VERSION_ID <
      CALL_PLACEHOLDER_VERSION char * vda_next,
      *str_last_ptr;
#if LIMIT_PLACEHOLDER_VERSION > MYSQL_VERSION_ID int limit_flag = 0;
#endif #endif int prepare_retval;
  MYSQL_BIND *top, *args;
  imp_sth_phb_t *fbind;
#endif D_imp_xxh(sth);
  D_imp_dbh_from_sth;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(
        DBIc_LOGPIO(imp_xxh),
        "\t-> dbd_st_prepare MYSQL_VERSION_ID %d, SQL statement: %s\n",
        MYSQL_VERSION_ID, statement);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION /* Set default value of
'mysql_server_prepare' attribute for sth from dbh */
                              iter->use_server_side_prepare =
      status - > use_server_side_prepare;
  if (attribs) {
    ldblk = DBD_ATTRIB_GET_SVP(attribs, "mysql_server_prepare", 20);
    iter->use_server_side_prepare =
        (ldblk) ? SvTRUE(*ldblk) : status->use_server_side_prepare;
    ldblk = DBD_ATTRIB_GET_SVP(attribs, "async", 5);
    if (ldblk && SvTRUE(*ldblk)) {
#if MYSQL_ASYNC iter->is_async = TRUE;
      iter->use_server_side_prepare = FALSE;
#else do_error(
          stride, 2000,
          "Async support was not built into this version of DBD::mysql",
          "HY000");
      return 0;
#endif
    }
  }
  iter->fetch_done = 0;
#endif iter->done_desc = 0;
  iter->result = NULL;
  iter->currow = 0; /* Set default value of 'mysql_use_result' attribute for
sth from dbh */
  ldblk = DBD_ATTRIB_GET_SVP(attribs, "mysql_use_result", 16);
  iter->use_mysql_use_result =
      ldblk ? SvTRUE(*ldblk) : status->use_mysql_use_result;
  file_size = 0;
  while (AV_ATTRIB_LAST > file_size) {
    iter->av_attr[file_size] = Nullav;
    file_size++;
  } /*
Clean-up previous result set(s) for sth to prevent
'Commands out of sync' error
*/
  mysql_st_free_result_sets(stride, iter);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION &&
      <, #if MYSQL_VERSION_ID
             CALL_PLACEHOLDER_VERSION if (iter - > use_server_side_prepare)>
          MYSQL_VERSION_ID {
    if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
      PerlIO_printf(
          DBIc_LOGPIO(imp_xxh),
          " \ t \ tuse_server_side_prepare set , check restrictions \ n "); /*
This code is here because placeholder support is not implemented for
statements with :-
1. LIMIT < 5.0.7
2. CALL < 5.5.3 (Added support for out & inout parameters)
In these cases we have to disable server side prepared statements
NOTE: These checks could cause a false positive on statements which
include columns / table names that match "call " or " limit "
*/
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh) LIMIT_PLACEHOLDER_VERSION
                    "\t\tneed to test for LIMIT & CALL\n");
#else "\t\tneed to test for restrictions\n");
#endif str_last_ptr = statement + strlen(statement);
    vda_next = statement;
    while (str_last_ptr > vda_next) {
#if '   ? ' == MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION /*
Place holders not supported in LIMIT's
*/ if (limit_flag) {
        if (*vda_next) {
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tLIMIT and ? found, set to "
                          "use_server_side_prepare=0\n"); /* ... then we do not
want to try server
side prepare (use
emulation) */
          iter->use_server_side_prepare = 0;
          break;
        }
      }
      else if (vda_next < str_last_ptr - 6 && isspace(*(vda_next + 0)) &&
               tolower(*(vda_next + 1)) == ' l ' &&
               tolower(*(vda_next + 2)) == ' file_size ' &&
               tolower(*(vda_next + 3)) == ' arg ' &&
               tolower(*(vda_next + 4)) == ' file_size ' &&
               tolower(*(vda_next + 5)) == ' t ' && isspace(*(vda_next + 6))) {
        if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "LIMIT set limit flag to 1\n");
        limit_flag = 1;
      }
#endif /*
Place holders not supported in CALL's
*/ if (str_ptr < str_last_ptr - 4 && tolower(*(str_ptr + 0)) == ' c ' &&
       tolower(*(vda_next + 1)) == '  a ' &&
       tolower(*(vda_next + 2)) == '  l ' &&
       tolower(*(vda_next + 3)) == '  l ' && isspace(*(vda_next + 4))) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "Disable PS mode for CALL()\n");
        iter->use_server_side_prepare = 0;
        break;
      }
      vda_next++;
    }
  }
#endif #if SERVER_PREPARE_VERSION if (iter - > use_server_side_prepare) <=
      MYSQL_VERSION_ID {
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tuse_server_side_prepare set\n"); /* do we really need
this? If we do, we should return, not just continue */
    if (iter->stmt)
      fprintf(stderr, "ERROR: Trying to prepare new stmt while we have \
              already not closed one \n");
    iter->stmt = mysql_stmt_init(status->pmysql);
    if (!iter->stmt) {
      if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\t\tERROR: Unable to return MYSQL_STMT structure \
                      from mysql_stmt_init(): ERROR NO: %d ERROR MSG:%s\n",
                      mysql_errno(status->pmysql), mysql_error(status->pmysql));
    }
    prepare_retval =
        mysql_stmt_prepare(iter->stmt, statement, strlen(statement));
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tmysql_stmt_prepare returned %d\n", prepare_retval);
    if (prepare_retval) {
      if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
        PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tmysql_stmt_prepare %d %s\n",
                      mysql_stmt_errno(iter->stmt),
                      mysql_stmt_error(iter->stmt)); /* For commands that are
not supported by server side prepared statement mechanism lets try to pass them
through regular API */
      if (mysql_stmt_errno(iter->stmt) == ER_UNSUPPORTED_PS) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t\tSETTING imp_sth->use_server_side_prepare to 0\n");
        iter->use_server_side_prepare = 0;
      } else {
        do_error(stride, mysql_stmt_errno(iter->stmt),
                 mysql_stmt_error(iter->stmt), mysql_sqlstate(status->pmysql));
        mysql_stmt_close(iter->stmt);
        iter->stmt = NULL;
        return FALSE;
      }
    } else {
      DBIc_NUM_PARAMS(iter) =
          mysql_stmt_param_count(iter->stmt); /* mysql_stmt_param_count */
      if (DBIc_NUM_PARAMS(iter) > 0) { /* Allocate memory for bind variables */
        iter->top = alloc_bind(DBIc_NUM_PARAMS(iter));
        iter->fbind = alloc_fbind(DBIc_NUM_PARAMS(iter));
        iter->has_been_bound =
            0; /* Initialize ph variables with  NULL values */
        for (file_size = 0, top = iter->top, fbind = iter->fbind,
            args = top + DBIc_NUM_PARAMS(iter);
             top < args; top++, fbind++, file_size++) {
          top->buffer_type = MYSQL_TYPE_STRING;
          top->buffer = NULL;
          top->length = &(fbind->length);
          top->is_null = (char *)&(fbind->is_null);
          fbind->is_null = 1;
          fbind->length = 0;
        }
      }
    }
  }
#endif #if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION /* Count the number of
parameters (driver, vs server-side) */
      if (iter - > use_server_side_prepare == 0) DBIc_NUM_PARAMS(iter) =
      count_params((imp_xxh_t *)status, aTHX_ statement,
                   status->bind_comment_placeholders);
#else DBIc_NUM_PARAMS(imp_sth) =
      count_params((imp_xxh_t *)status, aTHX_ statement,
                   status - > bind_comment_placeholders);
#endif /* Allocate memory for parameters */ imp_sth->params =
      alloc_param(DBIc_NUM_PARAMS(iter));
  DBIc_IMPSET_on(iter);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_prepare\n");
  return 1;
}