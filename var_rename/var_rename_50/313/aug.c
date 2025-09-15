dbd_st_prepare(SV *sth, imp_sth_t *imp_sth, char *next_out, SV *attribs) {
  int rs;
  SV **svp;
  dTHX;
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION #if MYSQL_VERSION_ID <
      CALL_PLACEHOLDER_VERSION char * oldval,
      *str_last_ptr;
#if MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION int limit_flag = 0;
#endif #endif int col_type, format;
  MYSQL_BIND *rotated_image, *obj;
  imp_sth_phb_t *fbind;
#endif D_imp_xxh(sth);
  D_imp_dbh_from_sth;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(
        DBIc_LOGPIO(imp_xxh),
        "\t-> dbd_st_prepare MYSQL_VERSION_ID %d, SQL statement: %s\n",
        MYSQL_VERSION_ID, next_out);
#if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION /* Set default value of 'mysql_server_prepare'
                                attribute for sth from dbh */
                                 imp_sth->use_server_side_prepare =
      config->use_server_side_prepare;
  if (attribs) {
    svp = DBD_ATTRIB_GET_SVP(attribs, "mysql_server_prepare", 20);
    imp_sth->use_server_side_prepare =
        (svp) ? SvTRUE(*svp) : config->use_server_side_prepare;
    svp = DBD_ATTRIB_GET_SVP(attribs, "async", 5);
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
  svp = DBD_ATTRIB_GET_SVP(attribs, "mysql_use_result", 16);
  imp_sth->use_mysql_use_result =
      svp ? SvTRUE(*svp) : config->use_mysql_use_result;
  for (rs = 0; rs < AV_ATTRIB_LAST; rs++)
    imp_sth->av_attr[rs] = Nullav; /*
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
#endif str_last_ptr = next_out + strlen(next_out);
    for (oldval = next_out; oldval < str_last_ptr; oldval++) {
#if MYSQL_VERSION_ID < LIMIT_PLACEHOLDER_VERSION /*
Place holders not supported in LIMIT's
*/ if (limit_flag) {
        if (*oldval == '?') {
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
      else if (oldval < str_last_ptr - 6 && isspace(*(oldval + 0)) &&
               tolower(*(oldval + 1)) == 'l' && tolower(*(oldval + 2)) == 'i' &&
               tolower(*(oldval + 3)) == 'm' && tolower(*(oldval + 4)) == 'i' &&
               tolower(*(oldval + 5)) == 't' && isspace(*(oldval + 6))) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "LIMIT set limit flag to 1\n");
        limit_flag = 1;
      }
#endif /*
Place holders not supported in CALL's
*/ if (oldval < str_last_ptr - 4 && tolower(*(oldval + 0)) == 'c' &&
       tolower(*(oldval + 1)) == 'a' && tolower(*(oldval + 2)) == 'l' &&
       tolower(*(oldval + 3)) == 'l' && isspace(*(oldval + 4))) {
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
    imp_sth->stmt = mysql_stmt_init(config->pmysql);
    if (!imp_sth->stmt) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\t\tERROR: Unable to return MYSQL_STMT structure \
                      from mysql_stmt_init(): ERROR NO: %d ERROR MSG:%s\n",
                      mysql_errno(config->pmysql), mysql_error(config->pmysql));
    }
    format = mysql_stmt_prepare(imp_sth->stmt, next_out, strlen(next_out));
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tmysql_stmt_prepare returned %d\n", format);
    if (format) {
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
                 mysql_sqlstate(config->pmysql));
        mysql_stmt_close(imp_sth->stmt);
        imp_sth->stmt = NULL;
        return FALSE;
      }
    } else {
      DBIc_NUM_PARAMS(imp_sth) =
          mysql_stmt_param_count(imp_sth->stmt); /* mysql_stmt_param_count */
      if (DBIc_NUM_PARAMS(imp_sth) > 0) {
        int metadata =
            imp_sth->stmt->fields != 0; /* Allocate memory for bind variables */
        imp_sth->rotated_image = alloc_bind(DBIc_NUM_PARAMS(imp_sth));
        imp_sth->fbind = alloc_fbind(DBIc_NUM_PARAMS(imp_sth));
        imp_sth->has_been_bound =
            0; /* Initialize ph variables with  NULL values */
        for (rs = 0, rotated_image = imp_sth->rotated_image,
            fbind = imp_sth->fbind,
            obj = rotated_image + DBIc_NUM_PARAMS(imp_sth);
             rotated_image < obj; rotated_image++, fbind++, rs++) { /*
if this statement has a result set, field types will be
correctly identified. If there is no result set, such as
with an INSERT, fields will not be defined, and all buffer_type
will default to MYSQL_TYPE_VAR_STRING
*/
          col_type =
              (metadata ? imp_sth->stmt->fields[rs].type : MYSQL_TYPE_STRING);
          rotated_image->buffer_type = mysql_to_perl_type(col_type);
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tmysql_to_perl_type returned %d\n", col_type);
          rotated_image->buffer = NULL;
          rotated_image->length = &(fbind->length);
          rotated_image->is_null = (char *)&(fbind->is_null);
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
      count_params((imp_xxh_t *)config, aTHX_ next_out,
                   config->bind_comment_placeholders);
#else DBIc_NUM_PARAMS(imp_sth) = count_params(
      (imp_xxh_t *)config, aTHX_ next_out, config->bind_comment_placeholders);
#endif /* Allocate memory for parameters */ imp_sth->params =
      alloc_param(DBIc_NUM_PARAMS(imp_sth));
  DBIc_IMPSET_on(imp_sth);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_prepare\n");
  return 1;
}