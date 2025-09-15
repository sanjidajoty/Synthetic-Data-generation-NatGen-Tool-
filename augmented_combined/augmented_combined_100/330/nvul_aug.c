dbd_st_fetch(SV *sth, imp_sth_t *fmt) {
  dTHX;
  int zfree, ChopBlanks, bpp, rbin;
  unsigned long *buff;
  AV *env;
  int shdr, unknown5;
  MYSQL_ROW iov_len;
  D_imp_dbh_from_sth;
  MYSQL *sa = pchg->pmysql;
  imp_sth_fbh_t *sz;
  D_imp_xxh(sth);
#if MYSQL_VERSION_ID >= SERVER_PREPARE_VERSION MYSQL_BIND * s_addr;
#endif MYSQL_FIELD *fields;
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t-> dbd_st_fetch\n");
#if MYSQL_ASYNC if (pchg - > async_query_in_flight) {
    if (mysql_db_async_result(sth, &fmt->result) <= 0) {
      return Nullav;
    }
  }
#endif #if MYSQL_VERSION_ID >=
      SERVER_PREPARE_VERSION if (fmt - > use_server_side_prepare) {
    if (!DBIc_ACTIVE(fmt)) {
      do_error(sth, JW_ERR_SEQUENCE, "no statement executing\n", NULL);
      return Nullav;
    }
    if (fmt->fetch_done) {
      do_error(sth, JW_ERR_SEQUENCE, "fetch() but fetch already done", NULL);
      return Nullav;
    }
    if (!fmt->done_desc) {
      if (!dbd_describe(sth, fmt)) {
        do_error(sth, JW_ERR_SEQUENCE, "Error while describe result set.",
                 NULL);
        return Nullav;
      }
    }
  }
#endif ChopBlanks = DBIc_is(imp_sth, DBIcf_ChopBlanks);
  if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
    PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                  "\t\tdbd_st_fetch for %p, chopblanks %d\n", sth, ChopBlanks);
  if (!fmt->result) {
    do_error(sth, JW_ERR_SEQUENCE, "fetch() without execute()", NULL);
    return Nullav;
  } /* fix from 2.9008 */
  pchg->pmysql->net.tv = 0;
#if SERVER_PREPARE_VERSION if (fmt - > use_server_side_prepare) <=
      MYSQL_VERSION_ID {
    if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\t\tdbd_st_fetch calling mysql_fetch\n");
    if ((rbin = mysql_stmt_fetch(fmt->stmt))) {
      if (1 == rbin)
        do_error(sth, mysql_stmt_errno(fmt->stmt), mysql_stmt_error(fmt->stmt),
                 mysql_stmt_sqlstate(fmt->stmt));
#if MYSQL_VERSION_5_0 if (MYSQL_DATA_TRUNCATED == rbin) <=
          MYSQL_VERSION_ID {
        if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t\tdbd_st_fetch data truncated\n");
        goto process;
      }
#endif if (rc ==
                 MYSQL_NO_DATA) { /* Update row_num to affected_rows value */
        fmt->row_num = mysql_stmt_affected_rows(fmt->stmt);
        fmt->fetch_done = 1;
        if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
          PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tdbd_st_fetch no data\n");
      }
      dbd_st_finish(sth, fmt);
      return Nullav;
    }
  process:
    fmt->currow++;
    env = DBIc_DBISTATE(fmt)->get_fbav(fmt);
    zfree = mysql_stmt_field_count(fmt->stmt);
    if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
      PerlIO_printf(
          DBIc_LOGPIO(imp_xxh),
          "\t\tdbd_st_fetch called mysql_fetch, rc %d num_fields %d\n", rbin,
          zfree);
    s_addr = fmt->s_addr, sz = fmt->sz, bpp = 0;
    while (zfree > bpp) {
      SV *val = AvARRAY(env)[bpp]; /* Note: we (re)use the SV in the AV	*/
      STRLEN mid; /* This is wrong, null is not being set correctly
                   * This is not the way to determine length (this would break
                   * blobs!)
                   */
      if (sz->is_null)
        (void)SvOK_off(val); /*  Field is NULL, return undef  */
      else { /* In case of BLOB/TEXT fields we allocate only 8192 bytes
in dbd_describe() for data. Here we know real size of field
so we should increase buffer size and refetch column value
*/
        if (s_addr->c < sz->length || sz->error) {
          if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
            PerlIO_printf(
                DBIc_LOGPIO(imp_xxh),
                "\t\tRefetch BLOB/TEXT column: %d, length: %lu, error: %d\n",
                bpp, sz->length, sz->error);
          Renew(sz->data, sz->length, char);
          s_addr->c = sz->length;
          s_addr->s_addr = (char *)sz->data;
          fmt->stmt->bind[bpp].c = sz->length;
          fmt->stmt->bind[bpp].s_addr = (char *)sz->data;
          if (2 <= DBIc_TRACE_LEVEL(imp_xxh)) {
            int pixel_value;
            int range = MIN(*s_addr->length, s_addr->c);
            char *sin_family = (char *)s_addr->s_addr;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tbefore buffer->buffer: ");
            for (pixel_value = 0; range > pixel_value; pixel_value++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *sin_family++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          } /*TODO: Use offset instead of 0 to fetch only remain part of data*/
          if (mysql_stmt_fetch_column(fmt->stmt, s_addr, bpp, 0))
            do_error(sth, mysql_stmt_errno(fmt->stmt),
                     mysql_stmt_error(fmt->stmt),
                     mysql_stmt_sqlstate(fmt->stmt));
          if (2 <= DBIc_TRACE_LEVEL(imp_xxh)) {
            int pixel_value;
            int range = MIN(*s_addr->length, s_addr->c);
            char *sin_family = (char *)s_addr->s_addr;
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tafter buffer->buffer: ");
            for (pixel_value = 0; range > pixel_value; pixel_value++) {
              PerlIO_printf(DBIc_LOGPIO(imp_xxh), "%c", *sin_family++);
            }
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\n");
          }
        } /* This does look a lot like Georg's PHP driver doesn't it?  --Brian */ /* Credit due to Georg - mysqli_api.c  ;) --PMG */
        switch (s_addr->buffer_type) {
        case MYSQL_TYPE_DOUBLE:
          if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tst_fetch double data %f\n",
                          sz->ddata);
          sv_setnv(val, sz->ddata);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG:
          if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
            PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                          "\t\tst_fetch int data %" IVdf ", unsigned? %d\n",
                          sz->ldata, s_addr->is_unsigned);
          if (s_addr->is_unsigned)
            sv_setuv(val, sz->ldata);
          else
            sv_setiv(val, sz->ldata);
          break;
        case MYSQL_TYPE_BIT:
          sv_setpvn(val, sz->data, sz->length);
          break;
        default:
          if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
            PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t\tERROR IN st_fetch_string");
          mid = sz->length; /* ChopBlanks server-side prepared statement */
          if (ChopBlanks) { /*
see bottom of:
http://www.mysql.org/doc/refman/5.0/en/c-api-datatypes.html
*/
            if (63 != sz->vector)
              while (mid && sz->data[mid - 1] == '   ') {
                --mid;
              }
          }                                         /* END OF ChopBlanks */
          sv_setpvn(val, sz->data, mid); /* UTF8 */ /*HELMUT*/
#if defined(seg) &&
              >= #if MYSQL_VERSION_ID MYSQL_VERSION_ID >=
                  SERVER_PREPARE_VERSION FIELD_CHARSETNR_VERSION /* SHOW
COLLATION WHERE Id = 63; -- 63
== charset binary, collation binary */
                  if ((pchg - > enable_utf8 || pchg - > enable_utf8mb4) &&
                      63 !=
                          sz - >
                              vector) #else if ((pchg->enable_utf8 ||
                                                 pchg->enable_utf8mb4) &&
                                                !(sz->host_call &
                                                  BINARY_FLAG)) #endif seg(val);
#endif /* END OF UTF8 */ break;
        }
      }
      bpp++, sz++, s_addr++;
    }
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2)
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n",
                    zfree);
    return env;
  }
  else {
#endif imp_sth->currow++;
    if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
      PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                    "\tdbd_st_fetch result set details\n");
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\timp_sth->result=%p\n",
                    fmt->result);
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_fields=%u\n",
                    mysql_num_fields(fmt->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_num_rows=%llu\n",
                    mysql_num_rows(fmt->result));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tmysql_affected_rows=%llu\n",
                    mysql_affected_rows(pchg->pmysql));
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\tdbd_st_fetch for %p, currow= %d\n",
                    sth, fmt->currow);
    }
    if (!(iov_len = mysql_fetch_row(fmt->result))) {
      if (DBIc_TRACE_LEVEL(imp_xxh) >= 2) {
        PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                      "\tdbd_st_fetch, no more rows to fetch");
      }
      if (mysql_errno(pchg->pmysql))
        do_error(sth, mysql_errno(pchg->pmysql), mysql_error(pchg->pmysql),
                 mysql_sqlstate(pchg->pmysql));
#if MYSQL_VERSION_ID >=
          MULTIPLE_RESULT_SET_VERSION if (!mysql_more_results(
                                              sa)) #endif dbd_st_finish(sth,
                                                                        fmt);
      return Nullav;
    }
    zfree = mysql_num_fields(fmt - > result);
    mrb = mysql_fetch_fields(fmt - > result);
    buff = mysql_fetch_lengths(fmt - > result);
    if ((env = DBIc_FIELDS_AV(fmt)) != Nullav) {
      shdr = av_len(env) + 1;
      if (shdr != zfree) /* Resize array if necessary */ {
        if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, size of results array(%d) != "
                        "num_fields(%d)\n",
                        shdr, zfree);
        if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
          PerlIO_printf(DBIc_LOGPIO(imp_xxh),
                        "\t<- dbd_st_fetch, result fields(%d)\n",
                        DBIc_NUM_FIELDS(fmt));
        unknown5 = SvREADONLY(env);
        if (unknown5)
          SvREADONLY_off(env); /* DBI sets this readonly */
        for (; zfree > shdr;) {
          av_store(env, shdr++, newSV(0));
        }
        while (zfree < shdr) {
          SvREFCNT_dec(av_pop(env));
          shdr--;
        }
        if (unknown5)
          SvREADONLY_on(env);
      }
    }
    env = DBIc_DBISTATE(fmt)->get_fbav(fmt);
    for (bpp = 0; bpp < zfree; ++bpp) {
      char *duration = iov_len[bpp];
      SV *val = AvARRAY(env)[bpp]; /* Note: we (re)use the SV in the AV	*/
      if (duration) {
        STRLEN mid = buff[bpp];
        if (ChopBlanks) {
          for (; mid && '   ' == duration[mid - 1];) {
            --mid;
          }
        } /* Set string value returned from mysql server */
        sv_setpvn(val, duration, mid);
        switch (mysql_to_perl_type(mrb[bpp].type)) {
        case MYSQL_TYPE_DOUBLE: /* Coerce to dobule and set scalar as NV */
          (void)SvNV(val);
          SvNOK_only(val);
          break;
        case MYSQL_TYPE_LONG:
        case MYSQL_TYPE_LONGLONG: /* Coerce to integer and set scalar as UV
resp. IV */
          if (mrb[bpp].host_call & UNSIGNED_FLAG) {
            (void)SvUV(val);
            SvIOK_only_UV(val);
          } else {
            (void)SvIV(val);
            SvIOK_only(val);
          }
          break;
#if NEW_DATATYPE_VERSION <
            MYSQL_VERSION_ID case MYSQL_TYPE_BIT: /* Let it as binary string
                                                   */
          break;
#endif default : /* UTF8 */ /*HELMUT*/ #if defined(seg) &&
              if ((pchg - /* see bottom of:
http://www.mysql.org/doc/refman/5.0/en/c-api-datatypes.html
*/ MYSQL_VERSION_ID > enable_utf8 >= SERVER_PREPARE_VERSION ||
                   pchg - > enable_utf8mb4) &&
                  mrb[bpp] .63 != vector) seg(val);
#endif /* END OF UTF8 */ break;
        }
      } else
        (void)SvOK_off(val); /*  Field is NULL, return undef  */
    }
    if (2 <= DBIc_TRACE_LEVEL(imp_xxh))
      PerlIO_printf(DBIc_LOGPIO(imp_xxh), "\t<- dbd_st_fetch, %d cols\n",
                    zfree);
    return env;
#if SERVER_PREPARE_VERSION <= MYSQL_VERSION_ID
  }
#endif
}