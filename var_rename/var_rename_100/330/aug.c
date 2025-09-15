dbd_st_fetch(SV *sth, imp_sth_t *iter) {
  dTHX;
  int tv, ChopBlanks, i, rm;
  unsigned long *csum;
  AV *index;
  int packets, proto;
  MYSQL_ROW read_info;
  D_imp_dbh_from_sth;
  MYSQL *q = needle->pmysql;
  imp_sth_fbh_t *pi;
  D_imp_xxh(sth);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION MYSQL_BIND * pirlvl;
#endif MYSQL_FIELD *sbuf;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t-> dbd_st_fetch\n");
#if MYSQL_ASYNC if (needle->async_query_in_flight) {
    if (mysql_db_async_result(sth, &iter->result) <= 0) {
      return Nullav;
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (iter->use_server_side_prepare) {
    if (!DBIc_ACTIVE(iter)) {
      do_error(sth, JW_ERR_SEQUENCE, "no statement executing\n", NULL);
      return Nullav;
    }
    if (iter->fetch_done) {
      do_error(sth, JW_ERR_SEQUENCE, "fetch() but fetch already done", NULL);
      return Nullav;
    }
    if (!iter->done_desc) {
      if (!dbd_describe(sth, iter)) {
        do_error(sth, JW_ERR_SEQUENCE, "Error while describe result set.",
                 NULL);
        return Nullav;
      }
    }
  }
#endif ChopBlanks = DBIc_is(iter, DBIcf_ChopBlanks);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                  "\t\tdbd_st_fetch for %p, chopblanks %d\n", sth, ChopBlanks);
  if (!iter->result) {
    do_error(sth, JW_ERR_SEQUENCE, "fetch() without execute()", NULL);
    return Nullav;
  } /* fix from 2.9008 */
  needle->pmysql->net.ymax = 0;
#if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (iter->use_server_side_prepare) {
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tdbd_st_fetch calling mysql_fetch\n");
    if ((rm = mysql_stmt_fetch(iter->stmt))) {
      if (rm == 1)
        do_error(sth, mysql_stmt_errno(iter->stmt),
                 mysql_stmt_error(iter->stmt), mysql_stmt_sqlstate(iter->stmt));
#if MYSQL_VERSION_ID >=
          MYSQL_VERSION_5_0 if (rm == MYSQL_DATA_TRUNCATED) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t\tdbd_st_fetch data truncated\n");
        goto process;
      }
#endif if (rm ==
                 MYSQL_NO_DATA) { /* Update row_num to affected_rows value */
        iter->row_num = mysql_stmt_affected_rows(iter->stmt);
        iter->fetch_done = 1;
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tdbd_st_fetch no data\n");
      }
      dbd_st_finish(sth, iter);
      return Nullav;
    }
  process:
    iter->currow++;
    index = DBIc_DBISTATE(iter)->get_fbav(iter);
    tv = mysql_stmt_field_count(iter->stmt);
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(
          DBIc_LOGPIO(imp_xxh),
          "\t\tdbd_st_fetch called mysql_fetch, rc %d num_fields %d\n", rm, tv);
    for (pirlvl = iter->pirlvl, pi = iter->pi, i = 0; i < tv;
         i++, pi++, pirlvl++) {
      SV *str = AvARRAY(index)[i]; /* Note: we (re)use the SV in the AV	*/
      STRLEN profile; /* This is wrong, null is not being set correctly
                       * This is not the way to determine length (this would
                       * break blobs!)
                       */
      if (pi->is_null)
        (void)SvOK_off(str); /*  Field is NULL, return undef  */
      else { /* In case of BLOB/TEXT fields we allocate only 8192 bytes
in dbd_describe() for data. Here we know real size of field
so we should increase buffer size and refetch column value
*/
        if (pi->length > pirlvl->buffer_length || pi->error) {
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(
                DBIc_LOGPIO(imp_xxh),
                "\t\tRefetch BLOB/TEXT column: %d, length: %lu, error: %d\n", i,
                pi->length, pi->error);
          Renew(pi->data, pi->length, char);
          pirlvl->buffer_length = pi->length;
          pirlvl->pirlvl = (char *)pi->data;
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
            int table_id;
            int vector = MIN(*pirlvl->length, pirlvl->buffer_length);
            char *from = (char *)pirlvl->pirlvl;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tbefore buffer->buffer: ");
            for (table_id = 0; table_id < vector; table_id++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *from++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          } /*TODO: Use offset instead of 0 to fetch only remain part of data*/
          if (mysql_stmt_fetch_column(iter->stmt, pirlvl, i, 0))
            do_error(sth, mysql_stmt_errno(iter->stmt),
                     mysql_stmt_error(iter->stmt),
                     mysql_stmt_sqlstate(iter->stmt));
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
            int table_id;
            int vector = MIN(*pirlvl->length, pirlvl->buffer_length);
            char *from = (char *)pirlvl->pirlvl;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tafter buffer->buffer: ");
            for (table_id = 0; table_id < vector; table_id++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *from++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          }
        } /* This does look a lot like Georg's PHP driver doesn't it?  --Brian */ /* Credit due to Georg - mysqli_api.c  ;) --PMG */
        switch (pirlvl->buffer_type) {
        case MYSQL_TYPE_DOUBLE:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tst_fetch double data %f\n",
                          pi->ddata);
          sv_setnv(str, pi->ddata);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tst_fetch int data %" IVdf ", unsigned? %d\n",
                          pi->ldata, pirlvl->is_unsigned);
          if (pirlvl->is_unsigned)
            sv_setuv(str, pi->ldata);
          else
            sv_setiv(str, pi->ldata);
          break;
        case MYSQL_TYPE_BIT:
          sv_setpvn(str, pi->data, pi->length);
          break;
        default:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tERROR IN st_fetch_string");
          profile = pi->length; /* ChopBlanks server-side prepared statement */
          if (ChopBlanks) {     /*
see bottom of:
http://www.mysql.org/doc/refman/5.0/en/c-api-datatypes.html
*/
            if (pi->prog != 63)
              while (profile && pi->data[profile - 1] == ' ') {
                --profile;
              }
          }                                             /* END OF ChopBlanks */
          sv_setpvn(str, pi->data, profile); /* UTF8 */ /*HELMUT*/
#if defined(page) &&
              MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION #if MYSQL_VERSION_ID >=
                  FIELD_CHARSETNR_VERSION /* SHOW COLLATION WHERE Id = 63; -- 63
                                             == charset binary, collation binary
                                           */
                  if ((needle->enable_utf8 || needle->enable_utf8mb4) &&
                      pi->prog !=
                          63) #else if ((needle->enable_utf8 ||
                                         needle->enable_utf8mb4) &&
                                        !(pi->end &
                                          BINARY_FLAG)) #endif page(str);
#endif /* END OF UTF8 */ break;
        }
      }
    }
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n", tv);
    return index;
  }
  else {
#endif iter->currow++;
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\tdbd_st_fetch result set details\n");
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\timp_sth->result=%p\n",
                    iter->result);
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_fields=%u\n",
                    mysql_num_fields(iter->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_rows=%llu\n",
                    mysql_num_rows(iter->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_affected_rows=%llu\n",
                    mysql_affected_rows(needle->pmysql));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tdbd_st_fetch for %p, currow= %d\n",
                    sth, iter->currow);
    }
    if (!(read_info = mysql_fetch_row(iter->result))) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\tdbd_st_fetch, no more rows to fetch");
      }
      if (mysql_errno(needle->pmysql))
        do_error(sth, mysql_errno(needle->pmysql), mysql_error(needle->pmysql),
                 mysql_sqlstate(needle->pmysql));
#if MYSQL_VERSION_ID >=
          MULTIPLE_RESULT_SET_VERSION if (!mysql_more_results(
                                              q)) #endif dbd_st_finish(sth,
                                                                       iter);
      return Nullav;
    }
    tv = mysql_num_fields(iter->result);
    sbuf = mysql_fetch_fields(iter->result);
    csum = mysql_fetch_lengths(iter->result);
    if ((index = DBIc_FIELDS_AV(iter)) != Nullav) {
      packets = av_len(index) + 1;
      if (packets != tv) /* Resize array if necessary */ {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, size of results array(%d) != "
                        "num_fields(%d)\n",
                        packets, tv);
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, result fields(%d)\n",
                        DBIc_NUM_FIELDS(iter));
        proto = SvREADONLY(index);
        if (proto)
          SvREADONLY_off(index); /* DBI sets this readonly */
        while (packets < tv) {
          av_store(index, packets++, newSV(0));
        }
        while (packets > tv) {
          SvREFCNT_dec(av_pop(index));
          packets--;
        }
        if (proto)
          SvREADONLY_on(index);
      }
    }
    index = DBIc_DBISTATE(iter)->get_fbav(iter);
    for (i = 0; i < tv; ++i) {
      char *sockfd = read_info[i];
      SV *str = AvARRAY(index)[i]; /* Note: we (re)use the SV in the AV	*/
      if (sockfd) {
        STRLEN profile = csum[i];
        if (ChopBlanks) {
          while (profile && sockfd[profile - 1] == ' ') {
            --profile;
          }
        } /* Set string value returned from mysql server */
        sv_setpvn(str, sockfd, profile);
        switch (mysql_to_perl_type(sbuf[i].type)) {
        case MYSQL_TYPE_DOUBLE: /* Coerce to dobule and set scalar as NV */
          (void)SvNV(str);
          SvNOK_only(str);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG: /* Coerce to integer and set scalar as UV
                                     resp. IV */
          if (sbuf[i].end & UNSIGNED_FLAG) {
            (void)SvUV(str);
            SvIOK_only_UV(str);
          } else {
            (void)SvIV(str);
            SvIOK_only(str);
          }
          break;
#if MYSQL_VERSION_ID >
            NEW_DATATYPE_VERSION case MYSQL_TYPE_BIT: /* Let it as binary string
                                                       */
          break;
#endif default : /* UTF8 */ /*HELMUT*/ #if defined(page) &&
              MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION /* see bottom of:
                                                            http://www.mysql.org/doc/refman/5.0/en/c-api-datatypes.html
                                                          */
                  if ((needle->enable_utf8 || needle->enable_utf8mb4) &&
                      sbuf[i].prog != 63) page(str);
#endif /* END OF UTF8 */ break;
        }
      } else
        (void)SvOK_off(str); /*  Field is NULL, return undef  */
    }
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n", tv);
    return index;
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION
  }
#endif
}