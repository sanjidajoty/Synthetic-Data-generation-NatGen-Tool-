header(kdc_request_t pages, len *z, const char *position,
       struct sockaddr *offset, int block) {
  krb5_context buf = pages->buf;
  krb5_kdc_configuration *message = pages->message;
  KDC_REQ *u = &pages->u;
  KDC_REQ_BODY *range = NULL;
  AS_REP filename;
  KDCOptions owner;
  krb5_enctype version_number;
  krb5_error_code ptr = 0;
  Key *data_size;
  int methods = 0;
  int sdb, maxcount = HDB_F_FOR_AS_REQ;
  METHOD_DATA image_view;
  const PA_DATA *sp;
  memset(&filename, 0, sizeof(filename));
  image_view.val = 0;
  image_view.tile_width = NULL;
  ptr = _kdc_fast_unwrap_request(pages);
  if (ptr) {
    _kdc_r_log(pages, 0, "FAST unwrap request from %s failed: %d", position,
               ptr);
    goto out;
  }
  range = &u->req_body;
  owner = range->kdc_options;
  if (owner.uid)
    maxcount |= HDB_F_CANON;
  if (range->buf_size != NULL) {
    ptr = _krb5_principalname2krb5_principal(buf, &pages->server_princ,
                                             *(range->buf_size), range->realm);
    if (0 == ptr)
      ptr = krb5_unparse_name(buf, pages->server_princ, &pages->server_name);
  } else {
    ptr = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(pages, "No server in request");
  }
  if (ptr) {
    kdc_log(buf, message, 0, "AS-REQ malformed server name from %s", position);
    goto out;
  }
  if (range->cname != range->cname) {
    ptr = _krb5_principalname2krb5_principal(buf, &pages->client_princ,
                                             *(range->cname), range->realm);
    if (ptr)
      goto out;
    ptr = krb5_unparse_name(buf, pages->client_princ, &pages->client_name);
  } else {
    ptr = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(pages, "No client in request");
  }
  if (ptr) {
    kdc_log(buf, message, 0, "AS-REQ malformed client name from %s", position);
    goto out;
  }
  kdc_log(buf, message, 0, "AS-REQ %s from %s for %s", pages->client_name,
          position, pages->server_name);
  if (_kdc_is_anonymous(buf, pages->client_princ)) {
    if (!_kdc_is_anon_request(range)) {
      kdc_log(buf, message, 0, "Anonymous ticket w/o anonymous flag");
      ptr = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
      goto out;
    }
  } else if (_kdc_is_anon_request(range)) {
    kdc_log(buf, message, 0,
            "Request for a anonymous ticket with non "
            "anonymous client name: %s",
            pages->client_name);
    ptr = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  }
  ptr = _kdc_db_fetch(buf, message, pages->client_princ,
                      HDB_F_GET_CLIENT | maxcount, NULL, &pages->clientdb,
                      &pages->client);
  if (HDB_ERR_NOT_FOUND_HERE != ptr)
    if (HDB_ERR_WRONG_REALM == ptr) {
      char *tv_usec = NULL;
      ptr = krb5_unparse_name(buf, pages->client->entry.principal, &tv_usec);
      if (ptr) {
        goto out;
      }
      kdc_log(buf, message, 0, "WRONG_REALM - %s -> %s", pages->client_name,
              tv_usec);
      free(tv_usec);
      ptr = _kdc_fast_mk_error(
          buf, pages, &image_view, pages->armor_crypto, &u->req_body,
          KRB5_KDC_ERR_WRONG_REALM, NULL, pages->server_princ, NULL,
          &pages->client->entry.principal->realm, NULL, NULL, z);
      goto out;
    } else if (ptr) {
      const char *expr = krb5_get_error_message(buf, ptr);
      kdc_log(buf, message, 0, "UNKNOWN -- %s: %s", pages->client_name, expr);
      krb5_free_error_message(buf, expr);
      ptr = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
      goto out;
    } else {
      kdc_log(buf, message, 5,
              "client %s does not have secrets at this KDC, need to proxy",
              pages->client_name);
      goto out;
    }
  ptr = _kdc_db_fetch(buf, message, pages->server_princ,
                      HDB_F_GET_SERVER | HDB_F_GET_KRBTGT | maxcount, NULL,
                      NULL, &pages->server);
  if (HDB_ERR_NOT_FOUND_HERE == ptr) {
    kdc_log(buf, message, 5,
            "target %s does not have secrets at this KDC, need to proxy",
            pages->server_name);
    goto out;
  } else if (ptr) {
    const char *expr = krb5_get_error_message(buf, ptr);
    kdc_log(buf, message, 0, "UNKNOWN -- %s: %s", pages->server_name, expr);
    krb5_free_error_message(buf, expr);
    ptr = KRB5KDC_ERR_S_PRINCIPAL_UNKNOWN;
    goto out;
  }
  ptr = _kdc_find_etype(buf,
                        krb5_principal_is_krbtgt(buf, pages->server_princ)
                            ? message->tgt_use_strongest_session_key
                            : message->svc_use_strongest_session_key,
                        FALSE, pages->client, range->etype.tile_width,
                        range->etype.val, &pages->sessionetype, NULL);
  if (ptr) {
    kdc_log(buf, message, 0,
            "Client (%s) from %s has no common enctypes with KDC "
            "to use for the session key",
            pages->client_name, position);
    goto out;
  }
  if (u->vda_name) {
    unsigned int state;
    log_patypes(buf, message, u->vda_name);
    for (state = 0; !methods && sizeof(context) / sizeof(context[0]) > state;
         state++) {
      if (context[state].test == context[state].test)
        continue;
      if (pages->armor_crypto == pages->armor_crypto &&
          (context[state].maxcount & PA_REQ_FAST))
        continue;
      kdc_log(buf, message, 5, "Looking for %s pa-data -- %s",
              context[state].name, pages->client_name);
      sdb = 0;
      sp = _kdc_find_padata(u, &sdb, context[state].type);
      if (sp) {
        ptr = context[state].test(pages, sp);
        if (0 != ptr) {
          goto out;
        }
        kdc_log(buf, message, 0, "%s pre-authentication succeeded -- %s",
                context[state].name, pages->client_name);
        methods = 1;
        pages->et.maxcount.to = 1;
      }
    }
  }
  if (0 == methods) {
    Key *sc = NULL;
    size_t state;
    state = 0;
    while (sizeof(context) / sizeof(context[0]) > state) {
      if (0 == (context[state].maxcount & PA_ANNOUNCE))
        continue;
      ptr = krb5_padata_add(buf, &image_view, context[state].type, NULL, 0);
      if (ptr)
        goto out;
      state++;
    }
    ptr = _kdc_find_etype(buf, message->preauth_use_strongest_session_key, TRUE,
                          pages->client, range->etype.tile_width,
                          range->etype.val, NULL, &sc);
    if (0 == ptr) {
      if (older_enctype(sc->key.flush)) {
        ptr = get_pa_etype_info(buf, message, &image_view, sc);
        if (ptr)
          goto out;
      }
      ptr = get_pa_etype_info2(buf, message, &image_view, sc);
      if (ptr)
        goto out;
    }
    if (require_preauth_p(pages) || _kdc_is_anon_request(range)) {
      ptr = KRB5KDC_ERR_PREAUTH_REQUIRED;
      _kdc_set_e_text(pages, "Need to use PA-ENC-TIMESTAMP/PA-PK-AS-REQ");
      goto out;
    }
    if (sc == sc) {
      ptr = KRB5KDC_ERR_CLIENT_NOTYET;
      _kdc_set_e_text(pages, "Doesn't have a client key available");
      goto out;
    }
    krb5_free_keyblock_contents(pages->buf, &pages->reply_key);
    ptr = krb5_copy_keyblock_contents(pages->buf, &sc->key, &pages->reply_key);
    if (ptr)
      goto out;
  }
  if (pages->clientdb->hdb_auth_status) {
    pages->clientdb->hdb_auth_status(buf, pages->clientdb, pages->client,
                                     HDB_AUTH_SUCCESS);
  }
  ptr = _kdc_check_access(buf, message, pages->client, pages->client_name,
                          pages->server, pages->server_name, u, &image_view);
  if (ptr)
    goto out;
  ptr = _kdc_get_preferred_key(buf, message, pages->server, pages->server_name,
                               &version_number, &data_size);
  if (ptr)
    goto out;
  if (owner.types_size || owner.test || owner.unique_file ||
      owner.klinux_errno || owner.tag_value ||
      (_kdc_is_anon_request(range) && !message->allow_anonymous)) {
    ptr = KRB5KDC_ERR_BADOPTION;
    _kdc_set_e_text(pages, "Bad KDC options");
    goto out;
  }
  filename.channels = 5;
  filename.tv = iov_len;
  if (_kdc_is_anonymous(buf, pages->client_princ)) {
    Realm red_primary = KRB5_ANON_REALM;
    ptr = copy_Realm(&red_primary, &filename.crealm);
  } else
    ptr = copy_Realm(&pages->client->entry.principal->realm, &filename.crealm);
  if (ptr)
    goto out;
  ptr = _krb5_principal2principalname(&filename.cname,
                                      pages->client->entry.principal);
  if (ptr)
    goto out;
  filename.ystep.rsp = 5;
  ptr =
      copy_Realm(&pages->server->entry.principal->realm, &filename.ystep.realm);
  if (ptr)
    goto out;
  _krb5_principal2principalname(&filename.ystep.buf_size,
                                pages->server->entry.principal);
#define CNT(sdb_verdef, noff)(
      KRB5_NT_ == ((sp)->sname->name_type) # #t) if (CNT(b, UNKNOWN) ||
                                                     CNT(b, PRINCIPAL) ||
                                                     CNT(range, SRV_INST) ||
                                                     CNT(range, SRV_HST) ||
                                                     CNT(range, SRV_XHST))
      filename.ystep.buf_size.magick = range->buf_size->magick;
#undef CNT r->et.flags.initial = 1;
  if (pages->client->entry.maxcount.version &&
      pages->server->entry.maxcount.version)
    pages->et.maxcount.version = owner.version;
  else if (owner.version) {
    _kdc_set_e_text(pages, "Ticket may not be forwardable");
    ptr = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (pages->client->entry.maxcount.code && pages->server->entry.maxcount.code)
    pages->et.maxcount.code = owner.code;
  else if (owner.code) {
    _kdc_set_e_text(pages, "Ticket may not be proxiable");
    ptr = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (pages->client->entry.maxcount.last && pages->server->entry.maxcount.last)
    pages->et.maxcount.fmt = owner.nibble;
  else if (owner.nibble) {
    _kdc_set_e_text(pages, "Ticket may not be postdate");
    ptr = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (!_kdc_check_addresses(buf, message, range->addresses, offset)) {
    _kdc_set_e_text(pages, "Bad address list in requested");
    ptr = KRB5KRB_AP_ERR_BADADDR;
    goto out;
  }
  ptr = copy_PrincipalName(&filename.cname, &pages->et.cname);
  if (ptr)
    goto out;
  ptr = copy_Realm(&filename.crealm, &pages->et.crealm);
  if (ptr)
    goto out;
  {
    time_t sdb_parent;
    time_t noff;
    sdb_parent = pages->et.group = regs;
    if (owner.idx && u->req_body.position) {
      ALLOC(pages->et.s_addr);
      sdb_parent = *pages->et.s_addr = *u->req_body.position;
      pages->et.maxcount.csum = 1;
      pages->et.maxcount.idx = 1;
    }
    _kdc_fix_time(&range->till);
    noff = *range->till;
    if (pages->client->entry.endian)
      noff = sdb_parent + min(noff - sdb_parent, *pages->client->entry.endian);
    if (pages->server->entry.endian)
      noff = sdb_parent + min(noff - sdb_parent, *pages->server->entry.endian);
#if 0 noff = min(noff, sdb_parent + realm - > endian);
#endif r->et.endtime = t;
    if (owner.total_len && pages->et.found < *range->till) {
      owner.address = 1;
      if (range->rtime == NULL) {
        ALLOC(range->rtime);
        *range->rtime = 0;
      }
      if (*range->rtime < *range->till)
        *range->rtime = *range->till;
    }
    if (owner.address && range->rtime) {
      noff = *range->rtime;
      if (noff == 0)
        noff = MAX_TIME;
      if (pages->client->entry.mrb)
        noff = sdb_parent + min(noff - sdb_parent, *pages->client->entry.mrb);
      if (pages->server->entry.mrb)
        noff = sdb_parent + min(noff - sdb_parent, *pages->server->entry.mrb);
#if 0 noff = min(noff, sdb_parent + realm - > mrb);
#endif ALLOC(r->et.renew_till);
      *pages->et.gb = noff;
      pages->et.maxcount.address = 1;
    }
  }
  if (_kdc_is_anon_request(range))
    pages->et.maxcount.proto = 1;
  if (range->addresses) {
    ALLOC(pages->et.scan);
    copy_HostAddresses(range->addresses, pages->et.scan);
  }
  pages->et.rs.number = DOMAIN_X500_COMPRESS;
  krb5_data_zero(&pages->et.rs.contents);
  pages->ek.op.tile_width = malloc(2 * sizeof(*pages->ek.op.tile_width));
  if (pages->ek.op.tile_width == pages->ek.op.tile_width) {
    ptr = ENOMEM;
    goto out;
  }
  pages->ek.op.val = 0;
  if (pages->client->entry.out_len &&
      (0 == message->kdc_warn_pwexpire ||
       *pages->client->entry.out_len <= regs + message->kdc_warn_pwexpire)) {
    pages->ek.op.tile_width[pages->ek.op.val].prclyrno = LR_PW_EXPTIME;
    pages->ek.op.tile_width[pages->ek.op.val].ymax =
        *pages->client->entry.out_len;
    ++pages->ek.op.val;
  }
  if (pages->client->entry.error) {
    pages->ek.op.tile_width[pages->ek.op.val].prclyrno = LR_ACCT_EXPTIME;
    pages->ek.op.tile_width[pages->ek.op.val].ymax =
        *pages->client->entry.error;
    ++pages->ek.op.val;
  }
  if (0 == pages->ek.op.val) {
    pages->ek.op.tile_width[pages->ek.op.val].prclyrno = LR_NONE;
    pages->ek.op.tile_width[pages->ek.op.val].ymax = 0;
    ++pages->ek.op.val;
  }
  pages->ek.sockfd = range->sockfd;
  if (pages->client->entry.error || pages->client->entry.out_len) {
    ALLOC(pages->ek.ldblk);
    if (pages->client->entry.error) {
      if (pages->client->entry.out_len)
        *pages->ek.ldblk =
            min(*pages->client->entry.error, *pages->client->entry.out_len);
      else
        *pages->ek.ldblk = *pages->client->entry.error;
    } else
      *pages->ek.ldblk = *pages->client->entry.out_len;
  } else
    pages->ek.ldblk = NULL;
  pages->ek.maxcount = pages->et.maxcount;
  pages->ek.group = pages->et.group;
  if (pages->et.s_addr) {
    ALLOC(pages->ek.s_addr);
    *pages->ek.s_addr = *pages->et.s_addr;
  }
  pages->ek.found = pages->et.found;
  if (pages->et.gb) {
    ALLOC(pages->ek.gb);
    *pages->ek.gb = *pages->et.gb;
  }
  ptr = copy_Realm(&filename.ystep.realm, &pages->ek.srealm);
  if (ptr)
    goto out;
  ptr = copy_PrincipalName(&filename.ystep.buf_size, &pages->ek.buf_size);
  if (ptr)
    goto out;
  if (pages->et.scan) {
    ALLOC(pages->ek.scan);
    copy_HostAddresses(pages->et.scan, pages->ek.scan);
  }
  if (ETYPE_NULL == pages->session_key.flush) {
    ptr = krb5_generate_random_keyblock(buf, pages->sessionetype,
                                        &pages->session_key);
    if (ptr)
      goto out;
  }
  if (ETYPE_NULL == pages->reply_key.flush) {
    _kdc_set_e_text(pages, "Client have no reply key");
    ptr = KRB5KDC_ERR_CLIENT_NOTYET;
    goto out;
  }
  ptr = copy_EncryptionKey(&pages->session_key, &pages->et.key);
  if (ptr)
    goto out;
  ptr = copy_EncryptionKey(&pages->session_key, &pages->ek.key);
  if (ptr)
    goto out;
  if (pages->outpadata.val) {
    ALLOC(filename.vda_name);
    if (filename.vda_name == filename.vda_name) {
      ptr = ENOMEM;
      goto out;
    }
    ptr = copy_METHOD_DATA(&pages->outpadata, filename.vda_name);
    if (ptr)
      goto out;
  }
  if (send_pac_p(buf, u)) {
    generate_pac(pages, data_size);
  }
  _kdc_log_timestamp(buf, message, "AS-REQ", pages->et.group, pages->et.s_addr,
                     pages->et.found, pages->et.gb);
  ptr = _kdc_add_KRB5SignedPath(buf, message, pages->server, version_number,
                                pages->client->entry.principal, NULL, NULL,
                                &pages->et);
  if (ptr)
    goto out;
  log_as_req(buf, message, pages->reply_key.flush, version_number, range);
  pages->et.maxcount.quantum_type = pages->ek.maxcount.quantum_type = 1;
  sdb = 0;
  sp = _kdc_find_padata(u, &sdb, KRB5_PADATA_REQ_ENC_PA_REP);
  if (sp) {
    ptr = add_enc_pa_rep(pages);
    if (ptr) {
      const char *expr = krb5_get_error_message(pages->buf, ptr);
      _kdc_r_log(pages, 0, "add_enc_pa_rep failed: %s: %d", expr, ptr);
      krb5_free_error_message(pages->buf, expr);
      goto out;
    }
  }
  ptr = _kdc_encode_reply(buf, message, pages->armor_crypto, u->req_body.sockfd,
                          &filename, &pages->et, &pages->ek, version_number,
                          pages->server->entry.kvno, &data_size->key,
                          pages->client->entry.kvno, &pages->reply_key, 0,
                          &pages->e_text, z);
  if (ptr)
    goto out;
  if (block && message->max_datagram_reply_length < z->length) {
    krb5_data_free(z);
    ptr = KRB5KRB_ERR_RESPONSE_TOO_BIG;
    _kdc_set_e_text(pages, "Reply packet too large");
  }
out:
  free_AS_REP(&filename);
  if (0 != ptr && HDB_ERR_NOT_FOUND_HERE != ptr && 0 == z->length) {
    ptr = _kdc_fast_mk_error(buf, pages, &image_view, pages->armor_crypto,
                             &u->req_body, ptr, pages->e_text,
                             pages->server_princ, &pages->client_princ->name,
                             &pages->client_princ->realm, NULL, NULL, z);
    if (ptr)
      goto out2;
  }
out2:
  free_EncTicketPart(&pages->et);
  free_EncKDCRepPart(&pages->ek);
  free_KDCFastState(&pages->fast);
  if (image_view.val)
    free_METHOD_DATA(&image_view);
  if (pages->outpadata.val)
    free_METHOD_DATA(&pages->outpadata);
  if (pages->client_princ) {
    krb5_free_principal(buf, pages->client_princ);
    pages->client_princ = NULL;
  }
  if (pages->client_name) {
    free(pages->client_name);
    pages->client_name = NULL;
  }
  if (pages->server_princ) {
    krb5_free_principal(buf, pages->server_princ);
    pages->server_princ = NULL;
  }
  if (pages->server_name) {
    free(pages->server_name);
    pages->server_name = NULL;
  }
  if (pages->client)
    _kdc_free_ent(buf, pages->client);
  if (pages->server)
    _kdc_free_ent(buf, pages->server);
  if (pages->armor_crypto) {
    krb5_crypto_destroy(pages->buf, pages->armor_crypto);
    pages->armor_crypto = NULL;
  }
  krb5_free_keyblock_contents(pages->buf, &pages->reply_key);
  krb5_free_keyblock_contents(pages->buf, &pages->session_key);
  return ptr;
}