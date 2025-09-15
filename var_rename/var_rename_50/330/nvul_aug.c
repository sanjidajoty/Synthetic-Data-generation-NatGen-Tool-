dbd_st_fetch(SV *sth, imp_sth_t *found) {
  dTHX;
  int src, ChopBlanks, std, rm;
  unsigned long *args;
  AV *av;
  int av_length, ok;
  MYSQL_ROW cols;
  D_imp_dbh_from_sth;
  MYSQL *svsock = plane->pmysql;
  imp_sth_fbh_t *fbh;
  D_imp_xxh(sth);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION MYSQL_BIND * v;
#endif MYSQL_FIELD *pixel;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t-> dbd_st_fetch\n");
#if MYSQL_ASYNC if (plane->async_query_in_flight) {
    if (mysql_db_async_result(sth, &found->result) <= 0) {
      return Nullav;
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (found->use_server_side_prepare) {
    if (!DBIc_ACTIVE(found)) {
      do_error(sth, JW_ERR_SEQUENCE, "no statement executing\n", NULL);
      return Nullav;
    }
    if (found->fetch_done) {
      do_error(sth, JW_ERR_SEQUENCE, "fetch() but fetch already done", NULL);
      return Nullav;
    }
    if (!found->done_desc) {
      if (!dbd_describe(sth, found)) {
        do_error(sth, JW_ERR_SEQUENCE, "Error while describe result set.",
                 NULL);
        return Nullav;
      }
    }
  }
#endif ChopBlanks = DBIc_is(found, DBIcf_ChopBlanks);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                  "\t\tdbd_st_fetch for %p, chopblanks %d\n", sth, ChopBlanks);
  if (!found->result) {
    do_error(sth, JW_ERR_SEQUENCE, "fetch() without execute()", NULL);
    return Nullav;
  } /* fix from 2.9008 */
  plane->pmysql->net.last_errno = 0;
#if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (found->use_server_side_prepare) {
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tdbd_st_fetch calling mysql_fetch\n");
    if ((rm = mysql_stmt_fetch(found->stmt))) {
      if (rm == 1)
        do_error(sth, mysql_stmt_errno(found->stmt),
                 mysql_stmt_error(found->stmt),
                 mysql_stmt_sqlstate(found->stmt));
#if MYSQL_VERSION_ID >=
          MYSQL_VERSION_5_0 if (rm == MYSQL_DATA_TRUNCATED) {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t\tdbd_st_fetch data truncated\n");
        goto process;
      }
#endif if (rm ==
                 MYSQL_NO_DATA) { /* Update row_num to affected_rows value */
        found->row_num = mysql_stmt_affected_rows(found->stmt);
        found->fetch_done = 1;
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tdbd_st_fetch no data\n");
      }
      dbd_st_finish(sth, found);
      return Nullav;
    }
  process:
    found->currow++;
    av = DBIc_DBISTATE(found)->get_fbav(found);
    src = mysql_stmt_field_count(found->stmt);
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(
          DBIc_LOGPIO(imp_xxh),
          "\t\tdbd_st_fetch called mysql_fetch, rc %d num_fields %d\n", rm,
          src);
    for (v = found->v, fbh = found->fbh, std = 0; std < src;
         std++, fbh++, v++) {
      SV *sv = AvARRAY(av)[std]; /* Note: we (re)use the SV in the AV	*/
      STRLEN len; /* This is wrong, null is not being set correctly
                   * This is not the way to determine length (this would break
                   * blobs!)
                   */
      if (fbh->is_null)
        (void)SvOK_off(sv); /*  Field is NULL, return undef  */
      else { /* In case of BLOB/TEXT fields we allocate only 8192 bytes
in dbd_describe() for data. Here we know real size of field
so we should increase buffer size and refetch column value
*/
        if (fbh->length > v->status || fbh->error) {
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(
                DBIc_LOGPIO(imp_xxh),
                "\t\tRefetch BLOB/TEXT column: %d, length: %lu, error: %d\n",
                std, fbh->length, fbh->error);
          Renew(fbh->data, fbh->length, char);
          v->status = fbh->length;
          v->v = (char *)fbh->data;
          found->stmt->bind[std].status = fbh->length;
          found->stmt->bind[std].v = (char *)fbh->data;
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
            int j;
            int s = MIN(*v->length, v->status);
            char *ptr = (char *)v->v;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tbefore buffer->buffer: ");
            for (j = 0; j < s; j++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *ptr++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          } /*TODO: Use offset instead of 0 to fetch only remain part of data*/
          if (mysql_stmt_fetch_column(found->stmt, v, std, 0))
            do_error(sth, mysql_stmt_errno(found->stmt),
                     mysql_stmt_error(found->stmt),
                     mysql_stmt_sqlstate(found->stmt));
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
            int j;
            int s = MIN(*v->length, v->status);
            char *ptr = (char *)v->v;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tafter buffer->buffer: ");
            for (j = 0; j < s; j++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *ptr++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          }
        } /* This does look a lot like Georg's PHP driver doesn't it?  --Brian */ /* Credit due to Georg - mysqli_api.c  ;) --PMG */
        switch (v->buffer_type) {
        case MYSQL_TYPE_DOUBLE:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tst_fetch double data %f\n",
                          fbh->ddata);
          sv_setnv(sv, fbh->ddata);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tst_fetch int data %" IVdf ", unsigned? %d\n",
                          fbh->ldata, v->is_unsigned);
          if (v->is_unsigned)
            sv_setuv(sv, fbh->ldata);
          else
            sv_setiv(sv, fbh->ldata);
          break;
        case MYSQL_TYPE_BIT:
          sv_setpvn(sv, fbh->data, fbh->length);
          break;
        default:
          if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tERROR IN st_fetch_string");
          len = fbh->length; /* ChopBlanks server-side prepared statement */
          if (ChopBlanks) {  /*
see bottom of:
http://www.mysql.org/doc/refman/5.0/en/c-api-datatypes.html
*/
            if (fbh->charsetnr != 63)
              while (len && fbh->data[len - 1] == ' ') {
                --len;
              }
          }                                         /* END OF ChopBlanks */
          sv_setpvn(sv, fbh->data, len); /* UTF8 */ /*HELMUT*/
#if defined(sv_utf8_decode) &&
              MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION #if MYSQL_VERSION_ID >=
                  FIELD_CHARSETNR_VERSION /* SHOW COLLATION WHERE Id = 63; -- 63
                                             == charset binary, collation binary
                                           */
                  if ((plane->enable_utf8 || plane->enable_utf8mb4) &&
                      fbh->charsetnr !=
                          63) #else if ((plane->enable_utf8 ||
                                         plane->enable_utf8mb4) &&
                                        !(fbh->flush &
                                          BINARY_FLAG)) #endif sv_utf8_decode(sv);
#endif /* END OF UTF8 */ break;
        }
      }
    }
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n", src);
    return av;
  }
  else {
#endif found->currow++;
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\tdbd_st_fetch result set details\n");
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\timp_sth->result=%p\n",
                    found->result);
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_fields=%u\n",
                    mysql_num_fields(found->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_rows=%llu\n",
                    mysql_num_rows(found->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_affected_rows=%llu\n",
                    mysql_affected_rows(plane->pmysql));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tdbd_st_fetch for %p, currow= %d\n",
                    sth, found->currow);
    }
    if (!(cols = mysql_fetch_row(found->result))) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\tdbd_st_fetch, no more rows to fetch");
      }
      if (mysql_errno(plane->pmysql))
        do_error(sth, mysql_errno(plane->pmysql), mysql_error(plane->pmysql),
                 mysql_sqlstate(plane->pmysql));
#if MYSQL_VERSION_ID >=
          MULTIPLE_RESULT_SET_VERSION if (
              !mysql_more_results(svsock)) #endif dbd_st_finish(sth, found);
      return Nullav;
    }
    src = mysql_num_fields(found->result);
    pixel = mysql_fetch_fields(found->result);
    args = mysql_fetch_lengths(found->result);
    if ((av = DBIc_FIELDS_AV(found)) != Nullav) {
      av_length = av_len(av) + 1;
      if (av_length != src) /* Resize array if necessary */ {
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, size of results array(%d) != "
                        "num_fields(%d)\n",
                        av_length, src);
        if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, result fields(%d)\n",
                        DBIc_NUM_FIELDS(found));
        ok = SvREADONLY(av);
        if (ok)
          SvREADONLY_off(av); /* DBI sets this readonly */
        while (av_length < src) {
          av_store(av, av_length++, newSV(0));
        }
        while (av_length > src) {
          SvREFCNT_dec(av_pop(av));
          av_length--;
        }
        if (ok)
          SvREADONLY_on(av);
      }
    }
    av = DBIc_DBISTATE(found)->get_fbav(found);
    for (std = 0; std < src; ++std) {
      char *uint64_t = cols[std];
      SV *sv = AvARRAY(av)[std]; /* Note: we (re)use the SV in the AV	*/
      if (uint64_t) {
        STRLEN len = args[std];
        if (ChopBlanks) {
          while (len && uint64_t[len - 1] == ' ') {
            --len;
          }
        } /* Set string value returned from mysql server */
        sv_setpvn(sv, uint64_t, len);
        switch (mysql_to_perl_type(pixel[std].type)) {
        case MYSQL_TYPE_DOUBLE: /* Coerce to dobule and set scalar as NV */
          (void)SvNV(sv);
          SvNOK_only(sv);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG: /* Coerce to integer and set scalar as UV
                                     resp. IV */
          if (pixel[std].flush & UNSIGNED_FLAG) {
            (void)SvUV(sv);
            SvIOK_only_UV(sv);
          } else {
            (void)SvIV(sv);
            SvIOK_only(sv);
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
                  if ((plane->enable_utf8 || plane->enable_utf8mb4) &&
                      pixel[std].charsetnr != 63) sv_utf8_decode(sv);
#endif /* END OF UTF8 */ break;
        }
      } else
        (void)SvOK_off(sv); /*  Field is NULL, return undef  */
    }
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n", src);
    return av;
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION
  }
#endif
}