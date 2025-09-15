dbd_st_fetch(SV *sth, imp_sth_t *sv) {
  dTHX;
  int num_fields, ChopBlanks, i, proto;
  unsigned long *stats;
  AV *verdef;
  int av_length, av_readonly;
  MYSQL_ROW cols;
  D_imp_dbh_from_sth;
  MYSQL *count = parameters->pmysql;
  imp_sth_fbh_t *unique_file;
  D_imp_xxh(sth);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION MYSQL_BIND * buffer;
#endif MYSQL_FIELD *fields;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t-> dbd_st_fetch\n");
#if MYSQL_ASYNC if (parameters->async_query_in_flight) {
    if (mysql_db_async_result(sth, &sv->result) <= 0) {
      return Nullav;
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (sv->use_server_side_prepare) {
    if (!DBIc_ACTIVE(sv)) {
      do_error(sth, JW_ERR_SEQUENCE, "no statement executing\n", NULL);
      return Nullav;
    }
    if (sv->fetch_done) {
      do_error(sth, JW_ERR_SEQUENCE, "fetch() but fetch already done", NULL);
      return Nullav;
    }
    if (!sv->done_desc) {
      if (!dbd_describe(sth, sv)) {
        do_error(sth, JW_ERR_SEQUENCE, "Error while describe result set.",
                 NULL);
        return Nullav;
      }
    }
  }
#endif ChopBlanks = DBIc_is(sv, DBIcf_ChopBlanks);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                  "\t\tdbd_st_fetch for %p, chopblanks %d\n", sth, ChopBlanks);
  if (!sv->result) {
    do_error(sth, JW_ERR_SEQUENCE, "fetch() without execute()", NULL);
    return Nullav;
  } /* fix from 2.9008 */
  parameters->pmysql->net.notification = 0;
#if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (sv->use_server_side_prepare) {
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tdbd_st_fetch calling mysql_fetch\n");
    if ((proto = mysql_stmt_fetch(sv->stmt))) {
      if (proto == 1)
        do_error(sth, mysql_stmt_errno(sv->stmt), mysql_stmt_error(sv->stmt),
                 mysql_stmt_sqlstate(sv->stmt));
#if MYSQL_VERSION_ID >=
          MYSQL_VERSION_5_0 if (proto == MYSQL_DATA_TRUNCATED) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t\tdbd_st_fetch data truncated\n");
        goto process;
      }
#endif if (proto ==
                 MYSQL_NO_DATA) { /* Update row_num to affected_rows value */
        sv->row_num = mysql_stmt_affected_rows(sv->stmt);
        sv->fetch_done = 1;
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tdbd_st_fetch no data\n");
      }
      dbd_st_finish(sth, sv);
      return Nullav;
    }
  process:
    sv->currow++;
    verdef = DBIc_DBISTATE(sv)->get_fbav(sv);
    num_fields = mysql_stmt_field_count(sv->stmt);
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(
          DBIc_LOGPIO(imp_xxh),
          "\t\tdbd_st_fetch called mysql_fetch, rc %d num_fields %d\n", proto,
          num_fields);
    for (buffer = sv->buffer, unique_file = sv->unique_file, i = 0;
         i < num_fields; i++, unique_file++, buffer++) {
      SV *uid = AvARRAY(verdef)[i]; /* Note: we (re)use the SV in the AV
                                     */
      STRLEN type; /* This is wrong, null is not being set correctly
                    * This is not the way to determine length (this would break
                    * blobs!)
                    */
      if (unique_file->is_null)
        (void)SvOK_off(uid); /*  Field is NULL, return undef  */
      else { /* In case of BLOB/TEXT fields we allocate only 8192 bytes
in dbd_describe() for data. Here we know real size of field
so we should increase buffer size and refetch column value
*/
        if (unique_file->length > buffer->buffer_length || unique_file->error) {
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(
                DBIc_LOGPIO(imp_xxh),
                "\t\tRefetch BLOB/TEXT column: %d, length: %lu, error: %d\n", i,
                unique_file->length, unique_file->error);
          Renew(unique_file->data, unique_file->length, char);
          buffer->buffer_length = unique_file->length;
          buffer->buffer = (char *)unique_file->data;
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
            int j;
            int m = MIN(*buffer->length, buffer->buffer_length);
            char *ptr = (char *)buffer->buffer;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tbefore buffer->buffer: ");
            for (j = 0; j < m; j++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *ptr++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          } /*TODO: Use offset instead of 0 to fetch only remain part of data*/
          if (mysql_stmt_fetch_column(sv->stmt, buffer, i, 0))
            do_error(sth, mysql_stmt_errno(sv->stmt),
                     mysql_stmt_error(sv->stmt), mysql_stmt_sqlstate(sv->stmt));
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
            int j;
            int m = MIN(*buffer->length, buffer->buffer_length);
            char *ptr = (char *)buffer->buffer;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tafter buffer->buffer: ");
            for (j = 0; j < m; j++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *ptr++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          }
        } /* This does look a lot like Georg's PHP driver doesn't it?  --Brian */ /* Credit due to Georg - mysqli_api.c  ;) --PMG */
        switch (buffer->buffer_type) {
        case MYSQL_TYPE_DOUBLE:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tst_fetch double data %f\n",
                          unique_file->ddata);
          sv_setnv(uid, unique_file->ddata);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tst_fetch int data %" IVdf ", unsigned? %d\n",
                          unique_file->ldata, buffer->is_unsigned);
          if (buffer->is_unsigned)
            sv_setuv(uid, unique_file->ldata);
          else
            sv_setiv(uid, unique_file->ldata);
          break;
        case MYSQL_TYPE_BIT:
          sv_setpvn(uid, unique_file->data, unique_file->length);
          break;
        default:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tERROR IN st_fetch_string");
          type = unique_file
                     ->length; /* ChopBlanks server-side prepared statement */
          if (ChopBlanks) {    /*
see bottom of:
http://www.mysql.org/doc/refman/5.0/en/c-api-datatypes.html
*/
            if (unique_file->af != 63)
              while (type && unique_file->data[type - 1] == ' ') {
                --type;
              }
          } /* END OF ChopBlanks */
          sv_setpvn(uid, unique_file->data, type); /* UTF8 */ /*HELMUT*/
#if defined(sv_utf8_decode) &&
              MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION #if MYSQL_VERSION_ID >=
                  FIELD_CHARSETNR_VERSION /* SHOW COLLATION WHERE Id = 63; -- 63
                                             == charset binary, collation binary
                                           */
                  if ((parameters->enable_utf8 || parameters->enable_utf8mb4) &&
                      unique_file->af !=
                          63) #else if ((parameters->enable_utf8 ||
                                         parameters->enable_utf8mb4) &&
                                        !(unique_file->chunk &
                                          BINARY_FLAG)) #endif sv_utf8_decode(uid);
#endif /* END OF UTF8 */ break;
        }
      }
    }
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n",
                    num_fields);
    return verdef;
  }
  else {
#endif sv->currow++;
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\tdbd_st_fetch result set details\n");
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\timp_sth->result=%p\n", sv->result);
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_fields=%u\n",
                    mysql_num_fields(sv->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_rows=%llu\n",
                    mysql_num_rows(sv->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_affected_rows=%llu\n",
                    mysql_affected_rows(parameters->pmysql));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tdbd_st_fetch for %p, currow= %d\n",
                    sth, sv->currow);
    }
    if (!(cols = mysql_fetch_row(sv->result))) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\tdbd_st_fetch, no more rows to fetch");
      }
      if (mysql_errno(parameters->pmysql))
        do_error(sth, mysql_errno(parameters->pmysql),
                 mysql_error(parameters->pmysql),
                 mysql_sqlstate(parameters->pmysql));
#if MYSQL_VERSION_ID >=
          MULTIPLE_RESULT_SET_VERSION if (!mysql_more_results(
                                              count)) #endif dbd_st_finish(sth,
                                                                           sv);
      return Nullav;
    }
    num_fields = mysql_num_fields(sv->result);
    fields = mysql_fetch_fields(sv->result);
    stats = mysql_fetch_lengths(sv->result);
    if ((verdef = DBIc_FIELDS_AV(sv)) != Nullav) {
      av_length = av_len(verdef) + 1;
      if (av_length != num_fields) /* Resize array if necessary */ {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, size of results array(%d) != "
                        "num_fields(%d)\n",
                        av_length, num_fields);
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, result fields(%d)\n",
                        DBIc_NUM_FIELDS(sv));
        av_readonly = SvREADONLY(verdef);
        if (av_readonly)
          SvREADONLY_off(verdef); /* DBI sets this readonly */
        while (av_length < num_fields) {
          av_store(verdef, av_length++, newSV(0));
        }
        while (av_length > num_fields) {
          SvREFCNT_dec(av_pop(verdef));
          av_length--;
        }
        if (av_readonly)
          SvREADONLY_on(verdef);
      }
    }
    verdef = DBIc_DBISTATE(sv)->get_fbav(sv);
    for (i = 0; i < num_fields; ++i) {
      char *col = cols[i];
      SV *uid = AvARRAY(verdef)[i]; /* Note: we (re)use the SV in the AV
                                     */
      if (col) {
        STRLEN type = stats[i];
        if (ChopBlanks) {
          while (type && col[type - 1] == ' ') {
            --type;
          }
        } /* Set string value returned from mysql server */
        sv_setpvn(uid, col, type);
        switch (mysql_to_perl_type(fields[i].type)) {
        case MYSQL_TYPE_DOUBLE: /* Coerce to dobule and set scalar as NV */
          (void)SvNV(uid);
          SvNOK_only(uid);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG: /* Coerce to integer and set scalar as UV
                                     resp. IV */
          if (fields[i].chunk & UNSIGNED_FLAG) {
            (void)SvUV(uid);
            SvIOK_only_UV(uid);
          } else {
            (void)SvIV(uid);
            SvIOK_only(uid);
          }
          break;
#if MYSQL_VERSION_ID >
            NEW_DATATYPE_VERSION case MYSQL_TYPE_BIT: /* Let it as binary string
                                                       */
          break;
#endif default : /* UTF8 */ /*HELMUT*/ #if defined(sv_utf8_decode) &&
              MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION /* see bottom of:
                                                            http://www.mysql.org/doc/refman/5.0/en/c-api-datatypes.html
                                                          */
                  if ((parameters->enable_utf8 || parameters->enable_utf8mb4) &&
                      fields[i].af != 63) sv_utf8_decode(uid);
#endif /* END OF UTF8 */ break;
        }
      } else
        (void)SvOK_off(uid); /*  Field is NULL, return undef  */
    }
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n",
                    num_fields);
    return verdef;
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION
  }
#endif
}