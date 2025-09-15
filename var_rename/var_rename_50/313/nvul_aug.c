dbd_st_prepare(SV *sth, imp_sth_t *imp_sth, char *iter, SV *rqst) {
  int csum;
  SV **svp;
  dTHX;
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION #if MYSQL_VERSION_ID <
      CALL_PLACEHOLDER_VERSION char * res,
      *ok;
#if MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION int result = 0;
#endif #endif int tv_usec;
  MYSQL_BIND *bind, *bind_end;
  imp_sth_phb_t *fbind;
#endif D_imp_xxh(sth);
  D_imp_dbh_from_sth;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(
        DBIc_LOGPIO(imp_xxh),
        "\t-> dbd_st_prepare MYSQL_VERSION_ID %d, SQL statement: %s\n",
        MYSQL_VERSION_ID, iter);
#if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION /* Set default value of 'mysql_server_prepare'
                                attribute for sth from dbh */
                                 imp_sth->use_server_side_prepare =
      imp_dbh->use_server_side_prepare;
  if (rqst) {
    svp = DBD_ATTRIB_GET_SVP(rqst, "mysql_server_prepare", 20);
    imp_sth->use_server_side_prepare =
        (svp) ? SvTRUE(*svp) : imp_dbh->use_server_side_prepare;
    svp = DBD_ATTRIB_GET_SVP(rqst, "async", 5);
    if (svp && SvTRUE(*svp)) {
#if MYSQL_ASYNC imp_sth->is_async = TRUE;
      imp_sth->use_server_side_prepare = FALSE;
#else do_error(
          sth, 2000,
          "Async support was not built into this version of DBD::mysql",
          "HY000");
      return 0;
#endif
    }
  }
  imp_sth->fetch_done = 0;
#endif imp_sth->done_desc = 0;
  imp_sth->result = NULL;
  imp_sth->currow = 0; /* Set default value of 'mysql_use_result' attribute for
                          sth from dbh */
  svp = DBD_ATTRIB_GET_SVP(rqst, "mysql_use_result", 16);
  imp_sth->use_mysql_use_result =
      svp ? SvTRUE(*svp) : imp_dbh->use_mysql_use_result;
  for (csum = 0; csum < AV_ATTRIB_LAST; csum++)
    imp_sth->av_attr[csum] = Nullav; /*
Clean-up previous result set(s) for sth to prevent
'Commands out of sync' error
*/
  mysql_st_free_result_sets(sth, imp_sth);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION &&
      MYSQL_VERSION_ID <
          CALL_PLACEHOLDER_VERSION if (imp_sth->use_server_side_prepare) {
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
#endif ok = iter + strlen(iter);
    for (res = iter; res < ok; res++) {
#if MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION /*
Place holders not supported in LIMIT's
*/ if (result) {
        if (*res == '?') {
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tLIMIT and ? found, set to "
                          "use_server_side_prepare=0\n"); /* ... then we do not
                                                             want to try server
                                                             side prepare (use
                                                             emulation) */
          imp_sth->use_server_side_prepare = 0;
          break;
        }
      }
      else if (res < ok - 6 && isspace(*(res + 0)) &&
               tolower(*(res + 1)) == 'l' && tolower(*(res + 2)) == 'i' &&
               tolower(*(res + 3)) == 'm' && tolower(*(res + 4)) == 'i' &&
               tolower(*(res + 5)) == 't' && isspace(*(res + 6))) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "LIMIT set limit flag to 1\n");
        result = 1;
      }
#endif /*
Place holders not supported in CALL's
*/ if (res < ok - 4 && tolower(*(res + 0)) == 'c' &&
       tolower(*(res + 1)) == 'a' && tolower(*(res + 2)) == 'l' &&
       tolower(*(res + 3)) == 'l' && isspace(*(res + 4))) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "Disable PS mode for CALL()\n");
        imp_sth->use_server_side_prepare = 0;
        break;
      }
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (imp_sth->use_server_side_prepare) {
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(
          DBIc_LOGPIO(imp_xxh),
          "\t\tuse_server_side_prepare set\n"); /* do we really need this? If we
                                                   do, we should return, not
                                                   just continue */
    if (imp_sth->stmt)
      fprintf(stderr, "ERROR: Trying to prepare new stmt while we have \
              already not closed one \n");
    imp_sth->stmt = mysql_stmt_init(imp_dbh->pmysql);
    if (!imp_sth->stmt) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\t\tERROR: Unable to return MYSQL_STMT structure \
                      from mysql_stmt_init(): ERROR NO: %d ERROR MSG:%s\n",
                      mysql_errno(imp_dbh->pmysql),
                      mysql_error(imp_dbh->pmysql));
    }
    tv_usec = mysql_stmt_prepare(imp_sth->stmt, iter, strlen(iter));
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tmysql_stmt_prepare returned %d\n", tv_usec);
    if (tv_usec) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
        PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tmysql_stmt_prepare %d %s\n",
                      mysql_stmt_errno(imp_sth->stmt),
                      mysql_stmt_error(imp_sth->stmt)); /* For commands that are
not supported by server side prepared statement mechanism lets try to pass them
through regular API */
      if (mysql_stmt_errno(imp_sth->stmt) == ER_UNSUPPORTED_PS) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t\tSETTING imp_sth->use_server_side_prepare to 0\n");
        imp_sth->use_server_side_prepare = 0;
      } else {
        do_error(sth, mysql_stmt_errno(imp_sth->stmt),
                 mysql_stmt_error(imp_sth->stmt),
                 mysql_sqlstate(imp_dbh->pmysql));
        mysql_stmt_close(imp_sth->stmt);
        imp_sth->stmt = NULL;
        return FALSE;
      }
    } else {
      DBIc_NUM_PARAMS(imp_sth) =
          mysql_stmt_param_count(imp_sth->stmt); /* mysql_stmt_param_count */
      if (DBIc_NUM_PARAMS(imp_sth) >
          0) { /* Allocate memory for bind variables */
        imp_sth->bind = alloc_bind(DBIc_NUM_PARAMS(imp_sth));
        imp_sth->fbind = alloc_fbind(DBIc_NUM_PARAMS(imp_sth));
        imp_sth->has_been_bound =
            0; /* Initialize ph variables with  NULL values */
        for (csum = 0, bind = imp_sth->bind, fbind = imp_sth->fbind,
            bind_end = bind + DBIc_NUM_PARAMS(imp_sth);
             bind < bind_end; bind++, fbind++, csum++) {
          bind->buffer_type = MYSQL_TYPE_STRING;
          bind->buffer = NULL;
          bind->length = &(fbind->length);
          bind->is_null = (char *)&(fbind->is_null);
          fbind->is_null = 1;
          fbind->length = 0;
        }
      }
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION /* Count the number of parameters (driver, vs
                                server-side) */
      if (imp_sth->use_server_side_prepare == 0) DBIc_NUM_PARAMS(imp_sth) =
      count_params((imp_xxh_t *)imp_dbh, aTHX_ iter,
                   imp_dbh->bind_comment_placeholders);
#else DBIc_NUM_PARAMS(imp_sth) = count_params(
      (imp_xxh_t *)imp_dbh, aTHX_ iter, imp_dbh->bind_comment_placeholders);
#endif /* Allocate memory for parameters */ imp_sth->params =
      alloc_param(DBIc_NUM_PARAMS(imp_sth));
  DBIc_IMPSET_on(imp_sth);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_prepare\n");
  return 1;
}