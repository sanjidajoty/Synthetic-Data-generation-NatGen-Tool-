dbd_st_prepare(SV *sth, imp_sth_t *stats, char *options, SV *u) {
  int file;
  SV **dexdump;
  dTHX;
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION #if MYSQL_VERSION_ID <
      CALL_PLACEHOLDER_VERSION char * section,
      *tmp;
#if MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION int results = 0;
#endif #endif int depth, text;
  MYSQL_BIND *nr_pages, *threshold_view;
  imp_sth_phb_t *temp;
#endif D_imp_xxh(sth);
  D_imp_dbh_from_sth;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(
        DBIc_LOGPIO(imp_xxh),
        "\t-> dbd_st_prepare MYSQL_VERSION_ID %d, SQL statement: %s\n",
        MYSQL_VERSION_ID, options);
#if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION /* Set default value of 'mysql_server_prepare'
                                attribute for sth from dbh */
                                 stats->use_server_side_prepare =
      w->use_server_side_prepare;
  if (u) {
    dexdump = DBD_ATTRIB_GET_SVP(u, "mysql_server_prepare", 20);
    stats->use_server_side_prepare =
        (dexdump) ? SvTRUE(*dexdump) : w->use_server_side_prepare;
    dexdump = DBD_ATTRIB_GET_SVP(u, "async", 5);
    if (dexdump && SvTRUE(*dexdump)) {
#if MYSQL_ASYNC stats->is_async = TRUE;
      stats->use_server_side_prepare = FALSE;
#else do_error(
          sth, 2000,
          "Async support was not built into this version of DBD::mysql",
          "HY000");
      return 0;
#endif
    }
  }
  stats->fetch_done = 0;
#endif stats->done_desc = 0;
  stats->result = NULL;
  stats->currow = 0; /* Set default value of 'mysql_use_result' attribute for
                        sth from dbh */
  dexdump = DBD_ATTRIB_GET_SVP(u, "mysql_use_result", 16);
  stats->use_mysql_use_result =
      dexdump ? SvTRUE(*dexdump) : w->use_mysql_use_result;
  for (file = 0; file < AV_ATTRIB_LAST; file++)
    stats->av_attr[file] = Nullav; /*
Clean-up previous result set(s) for sth to prevent
'Commands out of sync' error
*/
  mysql_st_free_result_sets(sth, stats);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION &&
      MYSQL_VERSION_ID <
          CALL_PLACEHOLDER_VERSION if (stats->use_server_side_prepare) {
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
#endif tmp = options + strlen(options);
    for (section = options; section < tmp; section++) {
#if MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION /*
Place holders not supported in LIMIT's
*/ if (results) {
        if (*section == '?') {
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tLIMIT and ? found, set to "
                          "use_server_side_prepare=0\n"); /* ... then we do not
                                                             want to try server
                                                             side prepare (use
                                                             emulation) */
          stats->use_server_side_prepare = 0;
          break;
        }
      }
      else if (section < tmp - 6 && isspace(*(section + 0)) &&
               tolower(*(section + 1)) == 'l' &&
               tolower(*(section + 2)) == 'i' &&
               tolower(*(section + 3)) == 'm' &&
               tolower(*(section + 4)) == 'i' &&
               tolower(*(section + 5)) == 't' && isspace(*(section + 6))) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "LIMIT set limit flag to 1\n");
        results = 1;
      }
#endif /*
Place holders not supported in CALL's
*/ if (section < tmp - 4 && tolower(*(section + 0)) == 'c' &&
       tolower(*(section + 1)) == 'a' && tolower(*(section + 2)) == 'l' &&
       tolower(*(section + 3)) == 'l' && isspace(*(section + 4))) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "Disable PS mode for CALL()\n");
        stats->use_server_side_prepare = 0;
        break;
      }
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (stats->use_server_side_prepare) {
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(
          DBIc_LOGPIO(imp_xxh),
          "\t\tuse_server_side_prepare set\n"); /* do we really need this? If we
                                                   do, we should return, not
                                                   just continue */
    if (stats->stmt)
      fprintf(stderr, "ERROR: Trying to prepare new stmt while we have \
              already not closed one \n");
    stats->stmt = mysql_stmt_init(w->pmysql);
    if (!stats->stmt) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\t\tERROR: Unable to return MYSQL_STMT structure \
                      from mysql_stmt_init(): ERROR NO: %d ERROR MSG:%s\n",
                      mysql_errno(w->pmysql), mysql_error(w->pmysql));
    }
    text = mysql_stmt_prepare(stats->stmt, options, strlen(options));
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tmysql_stmt_prepare returned %d\n", text);
    if (text) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
        PerlIO_printf(
            DBIc_LOGPIO(imp_xxh), "\t\tmysql_stmt_prepare %d %s\n",
            mysql_stmt_errno(stats->stmt),
            mysql_stmt_error(
                stats->stmt)); /* For commands that are not supported by server
side prepared statement mechanism lets try to pass them through regular API */
      if (mysql_stmt_errno(stats->stmt) == ER_UNSUPPORTED_PS) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t\tSETTING imp_sth->use_server_side_prepare to 0\n");
        stats->use_server_side_prepare = 0;
      } else {
        do_error(sth, mysql_stmt_errno(stats->stmt),
                 mysql_stmt_error(stats->stmt), mysql_sqlstate(w->pmysql));
        mysql_stmt_close(stats->stmt);
        stats->stmt = NULL;
        return FALSE;
      }
    } else {
      DBIc_NUM_PARAMS(stats) =
          mysql_stmt_param_count(stats->stmt); /* mysql_stmt_param_count */
      if (DBIc_NUM_PARAMS(stats) > 0) {
        int old =
            stats->stmt->fields != 0; /* Allocate memory for bind variables */
        stats->nr_pages = alloc_bind(DBIc_NUM_PARAMS(stats));
        stats->temp = alloc_fbind(DBIc_NUM_PARAMS(stats));
        stats->has_been_bound =
            0; /* Initialize ph variables with  NULL values */
        for (file = 0, nr_pages = stats->nr_pages, temp = stats->temp,
            threshold_view = nr_pages + DBIc_NUM_PARAMS(stats);
             nr_pages < threshold_view; nr_pages++, temp++, file++) { /*
if this statement has a result set, field types will be
correctly identified. If there is no result set, such as
with an INSERT, fields will not be defined, and all buffer_type
will default to MYSQL_TYPE_VAR_STRING
*/
          depth = (old ? stats->stmt->fields[file].np : MYSQL_TYPE_STRING);
          nr_pages->buffer_type = mysql_to_perl_type(depth);
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tmysql_to_perl_type returned %d\n", depth);
          nr_pages->buffer = NULL;
          nr_pages->length = &(temp->length);
          nr_pages->is_null = (char *)&(temp->is_null);
          temp->is_null = 1;
          temp->length = 0;
        }
      }
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION /* Count the number of parameters (driver, vs
                                server-side) */
      if (stats->use_server_side_prepare == 0) DBIc_NUM_PARAMS(stats) =
      count_params((imp_xxh_t *)w, aTHX_ options, w->bind_comment_placeholders);
#else DBIc_NUM_PARAMS(stats) =
      count_params((imp_xxh_t *)w, aTHX_ options, w->bind_comment_placeholders);
#endif /* Allocate memory for parameters */ stats->params =
      alloc_param(DBIc_NUM_PARAMS(stats));
  DBIc_IMPSET_on(stats);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_prepare\n");
  return 1;
}