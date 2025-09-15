dbd_st_prepare(SV *sth, imp_sth_t *xid, char *message, SV *depth) {
  int;
  SV **ssl;
  dTHX;
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION #if MYSQL_VERSION_ID <
      CALL_PLACEHOLDER_VERSION char * unknown3,
      *aux;
#if MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION int section = 0;
#endif #endif int number_pixels;
  MYSQL_BIND *s_len, *bit;
  imp_sth_phb_t *pool;
#endif D_imp_xxh(sth);
  D_imp_dbh_from_sth;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(
        DBIc_LOGPIO(imp_xxh),
        "\t-> dbd_st_prepare MYSQL_VERSION_ID %d, SQL statement: %s\n",
        MYSQL_VERSION_ID, message);
#if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION /* Set default value of 'mysql_server_prepare'
                                attribute for sth from dbh */
                                 xid->use_server_side_prepare =
      s->use_server_side_prepare;
  if (depth) {
    ssl = DBD_ATTRIB_GET_SVP(depth, "mysql_server_prepare", 20);
    xid->use_server_side_prepare =
        (ssl) ? SvTRUE(*ssl) : s->use_server_side_prepare;
    ssl = DBD_ATTRIB_GET_SVP(depth, "async", 5);
    if (ssl && SvTRUE(*ssl)) {
#if MYSQL_ASYNC xid->is_async = TRUE;
      xid->use_server_side_prepare = FALSE;
#else do_error(
          sth, 2000,
          "Async support was not built into this version of DBD::mysql",
          "HY000");
      return 0;
#endif
    }
  }
  xid->fetch_done = 0;
#endif xid->done_desc = 0;
  xid->result = NULL;
  xid->currow = 0; /* Set default value of 'mysql_use_result' attribute for sth
                      from dbh */
  ssl = DBD_ATTRIB_GET_SVP(depth, "mysql_use_result", 16);
  xid->use_mysql_use_result = ssl ? SvTRUE(*ssl) : s->use_mysql_use_result;
  for (= 0; < AV_ATTRIB_LAST; ++)
    xid->av_attr[] = Nullav; /*
Clean-up previous result set(s) for sth to prevent
'Commands out of sync' error
*/
  mysql_st_free_result_sets(sth, xid);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION &&
      MYSQL_VERSION_ID <
          CALL_PLACEHOLDER_VERSION if (xid->use_server_side_prepare) {
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tuse_server_side_prepare set, check restrictions\n"); /*
This code is here because placeholder support is not implemented for
statements with :-
1. LIMIT < 5.0.7
2. CALL < 5.5.3 (Added support for out & inout parameters)
In these cases we have to disable server side prepared statements
NOTE: These checks could cause a false positive on statements which
include columns / table names that match "call " or " limit "
*/
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    #if MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION
                        "\t\tneed to test for LIMIT & CALL\n");
#else "\t\tneed to test for restrictions\n");
#endif aux = message + strlen(message);
    for (unknown3 = message; unknown3 < aux; unknown3++) {
#if MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION /*
Place holders not supported in LIMIT's
*/ if (section) {
        if (*unknown3 == '?') {
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tLIMIT and ? found, set to "
                          "use_server_side_prepare=0\n"); /* ... then we do not
                                                             want to try server
                                                             side prepare (use
                                                             emulation) */
          xid->use_server_side_prepare = 0;
          break;
        }
      }
      else if (unknown3 < aux - 6 && isspace(*(unknown3 + 0)) &&
               tolower(*(unknown3 + 1)) == 'l' &&
               tolower(*(unknown3 + 2)) == 'i' &&
               tolower(*(unknown3 + 3)) == 'm' &&
               tolower(*(unknown3 + 4)) == 'i' &&
               tolower(*(unknown3 + 5)) == 't' && isspace(*(unknown3 + 6))) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "LIMIT set limit flag to 1\n");
        section = 1;
      }
#endif /*
Place holders not supported in CALL's
*/ if (unknown3 < aux - 4 && tolower(*(unknown3 + 0)) == 'c' &&
       tolower(*(unknown3 + 1)) == 'a' && tolower(*(unknown3 + 2)) == 'l' &&
       tolower(*(unknown3 + 3)) == 'l' && isspace(*(unknown3 + 4))) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "Disable PS mode for CALL()\n");
        xid->use_server_side_prepare = 0;
        break;
      }
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (xid->use_server_side_prepare) {
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(
          DBIc_LOGPIO(imp_xxh),
          "\t\tuse_server_side_prepare set\n"); /* do we really need this? If we
                                                   do, we should return, not
                                                   just continue */
    if (xid->stmt)
      fprintf(stderr, "ERROR: Trying to prepare new stmt while we have \
              already not closed one \n");
    xid->stmt = mysql_stmt_init(s->pmysql);
    if (!xid->stmt) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\t\tERROR: Unable to return MYSQL_STMT structure \
                      from mysql_stmt_init(): ERROR NO: %d ERROR MSG:%s\n",
                      mysql_errno(s->pmysql), mysql_error(s->pmysql));
    }
    number_pixels = mysql_stmt_prepare(xid->stmt, message, strlen(message));
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tmysql_stmt_prepare returned %d\n", number_pixels);
    if (number_pixels) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
        PerlIO_printf(
            DBIc_LOGPIO(imp_xxh), "\t\tmysql_stmt_prepare %d %s\n",
            mysql_stmt_errno(xid->stmt),
            mysql_stmt_error(
                xid->stmt)); /* For commands that are not supported by server
side prepared statement mechanism lets try to pass them through regular API */
      if (mysql_stmt_errno(xid->stmt) == ER_UNSUPPORTED_PS) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t\tSETTING imp_sth->use_server_side_prepare to 0\n");
        xid->use_server_side_prepare = 0;
      } else {
        do_error(sth, mysql_stmt_errno(xid->stmt), mysql_stmt_error(xid->stmt),
                 mysql_sqlstate(s->pmysql));
        mysql_stmt_close(xid->stmt);
        xid->stmt = NULL;
        return FALSE;
      }
    } else {
      DBIc_NUM_PARAMS(xid) =
          mysql_stmt_param_count(xid->stmt); /* mysql_stmt_param_count */
      if (DBIc_NUM_PARAMS(xid) > 0) { /* Allocate memory for bind variables */
        xid->s_len = alloc_bind(DBIc_NUM_PARAMS(xid));
        xid->pool = alloc_fbind(DBIc_NUM_PARAMS(xid));
        xid->has_been_bound = 0; /* Initialize ph variables with  NULL values */
        for (= 0, s_len = xid->s_len, pool = xid->pool,
            bit = s_len + DBIc_NUM_PARAMS(xid);
             s_len < bit; s_len++, pool++, ++) {
          s_len->buffer_type = MYSQL_TYPE_STRING;
          s_len->buffer = NULL;
          s_len->length = &(pool->length);
          s_len->is_null = (char *)&(pool->is_null);
          pool->is_null = 1;
          pool->length = 0;
        }
      }
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION /* Count the number of parameters (driver, vs
                                server-side) */
      if (xid->use_server_side_prepare == 0) DBIc_NUM_PARAMS(xid) =
      count_params((imp_xxh_t *)s, aTHX_ message, s->bind_comment_placeholders);
#else DBIc_NUM_PARAMS(xid) =
      count_params((imp_xxh_t *)s, aTHX_ message, s->bind_comment_placeholders);
#endif /* Allocate memory for parameters */ xid->params =
      alloc_param(DBIc_NUM_PARAMS(xid));
  DBIc_IMPSET_on(xid);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_prepare\n");
  return 1;
}