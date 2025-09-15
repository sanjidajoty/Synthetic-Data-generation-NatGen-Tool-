dbd_st_fetch(SV *sth, imp_sth_t *property) {
  dTHX;
  int ptr, ChopBlanks, mod, nc;
  unsigned long *parent;
  AV *notification;
  int j, endian;
  MYSQL_ROW tmp2;
  D_imp_dbh_from_sth;
  MYSQL *next_in = mrb->pmysql;
  imp_sth_fbh_t *buf;
  D_imp_xxh(sth);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION MYSQL_BIND * prclyrno;
#endif MYSQL_FIELD *state;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t-> dbd_st_fetch\n");
#if MYSQL_ASYNC if (mrb->async_query_in_flight) {
    if (mysql_db_async_result(sth, &property->result) <= 0) {
      return Nullav;
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (property->use_server_side_prepare) {
    if (!DBIc_ACTIVE(property)) {
      do_error(sth, JW_ERR_SEQUENCE, "no statement executing\n", NULL);
      return Nullav;
    }
    if (property->fetch_done) {
      do_error(sth, JW_ERR_SEQUENCE, "fetch() but fetch already done", NULL);
      return Nullav;
    }
    if (!property->done_desc) {
      if (!dbd_describe(sth, property)) {
        do_error(sth, JW_ERR_SEQUENCE, "Error while describe result set.",
                 NULL);
        return Nullav;
      }
    }
  }
#endif ChopBlanks = DBIc_is(property, DBIcf_ChopBlanks);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                  "\t\tdbd_st_fetch for %p, chopblanks %d\n", sth, ChopBlanks);
  if (!property->result) {
    do_error(sth, JW_ERR_SEQUENCE, "fetch() without execute()", NULL);
    return Nullav;
  } /* fix from 2.9008 */
  mrb->pmysql->net.token = 0;
#if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (property->use_server_side_prepare) {
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tdbd_st_fetch calling mysql_fetch\n");
    if ((nc = mysql_stmt_fetch(property->stmt))) {
      if (nc == 1)
        do_error(sth, mysql_stmt_errno(property->stmt),
                 mysql_stmt_error(property->stmt),
                 mysql_stmt_sqlstate(property->stmt));
#if MYSQL_VERSION_ID >=
          MYSQL_VERSION_5_0 if (nc == MYSQL_DATA_TRUNCATED) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t\tdbd_st_fetch data truncated\n");
        goto process;
      }
#endif if (nc ==
                 MYSQL_NO_DATA) { /* Update row_num to affected_rows value */
        property->row_num = mysql_stmt_affected_rows(property->stmt);
        property->fetch_done = 1;
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tdbd_st_fetch no data\n");
      }
      dbd_st_finish(sth, property);
      return Nullav;
    }
  process:
    property->currow++;
    notification = DBIc_DBISTATE(property)->get_fbav(property);
    ptr = mysql_stmt_field_count(property->stmt);
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(
          DBIc_LOGPIO(imp_xxh),
          "\t\tdbd_st_fetch called mysql_fetch, rc %d num_fields %d\n", nc,
          ptr);
    for (prclyrno = property->prclyrno, buf = property->buf, mod = 0; mod < ptr;
         mod++, buf++, prclyrno++) {
      SV *pc = AvARRAY(
          notification)[mod]; /* Note: we (re)use the SV in the AV	*/
      STRLEN op;              /* This is wrong, null is not being set correctly
                               * This is not the way to determine length (this would break
                               * blobs!)
                               */
      if (buf->is_null)
        (void)SvOK_off(pc); /*  Field is NULL, return undef  */
      else { /* In case of BLOB/TEXT fields we allocate only 8192 bytes
in dbd_describe() for data. Here we know real size of field
so we should increase buffer size and refetch column value
*/
        if (buf->length > prclyrno->cp || buf->error) {
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(
                DBIc_LOGPIO(imp_xxh),
                "\t\tRefetch BLOB/TEXT column: %d, length: %lu, error: %d\n",
                mod, buf->length, buf->error);
          Renew(buf->data, buf->length, char);
          prclyrno->cp = buf->length;
          prclyrno->prclyrno = (char *)buf->data;
          property->stmt->bind[mod].cp = buf->length;
          property->stmt->bind[mod].prclyrno = (char *)buf->data;
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
            int env;
            int net = MIN(*prclyrno->length, prclyrno->cp);
            char *table_id = (char *)prclyrno->prclyrno;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tbefore buffer->buffer: ");
            for (env = 0; env < net; env++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *table_id++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          } /*TODO: Use offset instead of 0 to fetch only remain part of data*/
          if (mysql_stmt_fetch_column(property->stmt, prclyrno, mod, 0))
            do_error(sth, mysql_stmt_errno(property->stmt),
                     mysql_stmt_error(property->stmt),
                     mysql_stmt_sqlstate(property->stmt));
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
            int env;
            int net = MIN(*prclyrno->length, prclyrno->cp);
            char *table_id = (char *)prclyrno->prclyrno;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tafter buffer->buffer: ");
            for (env = 0; env < net; env++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *table_id++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          }
        } /* This does look a lot like Georg's PHP driver doesn't it?  --Brian */ /* Credit due to Georg - mysqli_api.c  ;) --PMG */
        switch (prclyrno->buffer_type) {
        case MYSQL_TYPE_DOUBLE:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tst_fetch double data %f\n",
                          buf->ddata);
          sv_setnv(pc, buf->ddata);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tst_fetch int data %" IVdf ", unsigned? %d\n",
                          buf->ldata, prclyrno->is_unsigned);
          if (prclyrno->is_unsigned)
            sv_setuv(pc, buf->ldata);
          else
            sv_setiv(pc, buf->ldata);
          break;
        case MYSQL_TYPE_BIT:
          sv_setpvn(pc, buf->data, buf->length);
          break;
        default:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tERROR IN st_fetch_string");
          op = buf->length; /* ChopBlanks server-side prepared statement */
          if (ChopBlanks) { /*
see bottom of:
http://www.mysql.org/doc/refman/5.0/en/c-api-datatypes.html
*/
            if (buf->clone_info != 63)
              while (op && buf->data[op - 1] == ' ') {
                --op;
              }
          }                                        /* END OF ChopBlanks */
          sv_setpvn(pc, buf->data, op); /* UTF8 */ /*HELMUT*/
#if defined(ystep) &&
              MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION #if MYSQL_VERSION_ID >=
                  FIELD_CHARSETNR_VERSION /* SHOW COLLATION WHERE Id = 63; -- 63
                                             == charset binary, collation binary
                                           */
                  if ((mrb->enable_utf8 || mrb->enable_utf8mb4) &&
                      buf->clone_info !=
                          63) #else if ((mrb->enable_utf8 ||
                                         mrb->enable_utf8mb4) &&
                                        !(buf->nibble &
                                          BINARY_FLAG)) #endif ystep(pc);
#endif /* END OF UTF8 */ break;
        }
      }
    }
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n", ptr);
    return notification;
  }
  else {
#endif property->currow++;
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\tdbd_st_fetch result set details\n");
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\timp_sth->result=%p\n",
                    property->result);
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_fields=%u\n",
                    mysql_num_fields(property->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_rows=%llu\n",
                    mysql_num_rows(property->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_affected_rows=%llu\n",
                    mysql_affected_rows(mrb->pmysql));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tdbd_st_fetch for %p, currow= %d\n",
                    sth, property->currow);
    }
    if (!(tmp2 = mysql_fetch_row(property->result))) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\tdbd_st_fetch, no more rows to fetch");
      }
      if (mysql_errno(mrb->pmysql))
        do_error(sth, mysql_errno(mrb->pmysql), mysql_error(mrb->pmysql),
                 mysql_sqlstate(mrb->pmysql));
#if MYSQL_VERSION_ID >=
          MULTIPLE_RESULT_SET_VERSION if (
              !mysql_more_results(next_in)) #endif dbd_st_finish(sth, property);
      return Nullav;
    }
    ptr = mysql_num_fields(property->result);
    state = mysql_fetch_fields(property->result);
    parent = mysql_fetch_lengths(property->result);
    if ((notification = DBIc_FIELDS_AV(property)) != Nullav) {
      j = av_len(notification) + 1;
      if (j != ptr) /* Resize array if necessary */ {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, size of results array(%d) != "
                        "num_fields(%d)\n",
                        j, ptr);
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, result fields(%d)\n",
                        DBIc_NUM_FIELDS(property));
        endian = SvREADONLY(notification);
        if (endian)
          SvREADONLY_off(notification); /* DBI sets this readonly */
        while (j < ptr) {
          av_store(notification, j++, newSV(0));
        }
        while (j > ptr) {
          SvREFCNT_dec(av_pop(notification));
          j--;
        }
        if (endian)
          SvREADONLY_on(notification);
      }
    }
    notification = DBIc_DBISTATE(property)->get_fbav(property);
    for (mod = 0; mod < ptr; ++mod) {
      char *key = tmp2[mod];
      SV *pc = AvARRAY(
          notification)[mod]; /* Note: we (re)use the SV in the AV	*/
      if (key) {
        STRLEN op = parent[mod];
        if (ChopBlanks) {
          while (op && key[op - 1] == ' ') {
            --op;
          }
        } /* Set string value returned from mysql server */
        sv_setpvn(pc, key, op);
        switch (mysql_to_perl_type(state[mod].type)) {
        case MYSQL_TYPE_DOUBLE: /* Coerce to dobule and set scalar as NV */
          (void)SvNV(pc);
          SvNOK_only(pc);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG: /* Coerce to integer and set scalar as UV
                                     resp. IV */
          if (state[mod].nibble & UNSIGNED_FLAG) {
            (void)SvUV(pc);
            SvIOK_only_UV(pc);
          } else {
            (void)SvIV(pc);
            SvIOK_only(pc);
          }
          break;
#if MYSQL_VERSION_ID >
            NEW_DATATYPE_VERSION case MYSQL_TYPE_BIT: /* Let it as binary string
                                                       */
          break;
#endif default : /* UTF8 */ /*HELMUT*/ #if defined(ystep) &&
              MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION /* see bottom of:
                                                            http://www.mysql.org/doc/refman/5.0/en/c-api-datatypes.html
                                                          */
                  if ((mrb->enable_utf8 || mrb->enable_utf8mb4) &&
                      state[mod].clone_info != 63) ystep(pc);
#endif /* END OF UTF8 */ break;
        }
      } else
        (void)SvOK_off(pc); /*  Field is NULL, return undef  */
    }
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n", ptr);
    return notification;
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION
  }
#endif
}