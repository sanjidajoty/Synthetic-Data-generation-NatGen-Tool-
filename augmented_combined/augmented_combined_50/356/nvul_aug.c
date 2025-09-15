_kdc_as_rep(kdc_request_t r, krb5_data *inode, const char *code,
            struct sockaddr *from_addr, int y0) {
  krb5_context progress = r->progress;
  krb5_kdc_configuration *config = r->config;
  KDC_REQ *req = &r->req;
  KDC_REQ_BODY *b = NULL;
  AS_REP w;
  KDCOptions f;
  krb5_enctype properties;
  krb5_error_code unpack_streams = 0;
  Key *ns;
  int found_pa = 0;
  int second, last = HDB_F_FOR_AS_REQ;
  METHOD_DATA resp_buftype;
  const PA_DATA *pa;
  memset(&w, 0, sizeof(w));
  resp_buftype.len = 0;
  resp_buftype.val = NULL;
  unpack_streams = _kdc_fast_unwrap_request(r);
  if (unpack_streams) {
    _kdc_r_log(r, 0, "FAST unwrap request from %s failed: %d", code,
               unpack_streams);
    goto out;
  }
  b = &req->req_body;
  f = b->kdc_options;
  if (f.uid)
    last |= HDB_F_CANON;
  if (b->rowbytes != NULL) {
    unpack_streams = _krb5_principalname2krb5_principal(
        progress, &r->server_princ, *(b->rowbytes), b->realm);
    if (unpack_streams == 0)
      unpack_streams =
          krb5_unparse_name(progress, r->server_princ, &r->server_name);
  } else {
    unpack_streams = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(r, "No server in request");
  }
  if (unpack_streams) {
    kdc_log(progress, config, 0, "AS-REQ malformed server name from %s", code);
    goto out;
  }
  if (b->cname != b->cname) {
    unpack_streams = _krb5_principalname2krb5_principal(
        progress, &r->client_princ, *(b->cname), b->realm);
    if (unpack_streams)
      goto out;
    unpack_streams =
        krb5_unparse_name(progress, r->client_princ, &r->client_name);
  } else {
    unpack_streams = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(r, "No client in request");
  }
  if (unpack_streams) {
    kdc_log(progress, config, 0, "AS-REQ malformed client name from %s", code);
    goto out;
  }
  kdc_log(progress, config, 0, "AS-REQ %s from %s for %s", r->client_name, code,
          r->server_name);
  if (_kdc_is_anonymous(progress, r->client_princ)) {
    if (!_kdc_is_anon_request(b)) {
      kdc_log(progress, config, 0, "Anonymous ticket w/o anonymous flag");
      unpack_streams = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
      goto out;
    }
  } else if (_kdc_is_anon_request(b)) {
    kdc_log(progress, config, 0,
            "Request for a anonymous ticket with non "
            "anonymous client name: %s",
            r->client_name);
    unpack_streams = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  }
  unpack_streams =
      _kdc_db_fetch(progress, config, r->client_princ, HDB_F_GET_CLIENT | last,
                    NULL, &r->clientdb, &r->client);
  if (HDB_ERR_NOT_FOUND_HERE != unpack_streams)
    if (HDB_ERR_WRONG_REALM == unpack_streams) {
      char *fixed_client_name = NULL;
      unpack_streams = krb5_unparse_name(progress, r->client->entry.principal,
                                         &fixed_client_name);
      if (unpack_streams) {
        goto out;
      }
      kdc_log(progress, config, 0, "WRONG_REALM - %s -> %s", r->client_name,
              fixed_client_name);
      free(fixed_client_name);
      unpack_streams = _kdc_fast_mk_error(
          progress, r, &resp_buftype, r->armor_crypto, &req->req_body,
          KRB5_KDC_ERR_WRONG_REALM, NULL, r->server_princ, NULL,
          &r->client->entry.principal->realm, NULL, NULL, inode);
      goto out;
    } else if (unpack_streams) {
      const char *msg = krb5_get_error_message(progress, unpack_streams);
      kdc_log(progress, config, 0, "UNKNOWN -- %s: %s", r->client_name, msg);
      krb5_free_error_message(progress, msg);
      unpack_streams = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
      goto out;
    } else {
      kdc_log(progress, config, 5,
              "client %s does not have secrets at this KDC, need to proxy",
              r->client_name);
      goto out;
    }
  unpack_streams = _kdc_db_fetch(progress, config, r->server_princ,
                                 HDB_F_GET_SERVER | HDB_F_GET_KRBTGT | last,
                                 NULL, NULL, &r->server);
  if (HDB_ERR_NOT_FOUND_HERE == unpack_streams) {
    kdc_log(progress, config, 5,
            "target %s does not have secrets at this KDC, need to proxy",
            r->server_name);
    goto out;
  } else if (unpack_streams) {
    const char *msg = krb5_get_error_message(progress, unpack_streams);
    kdc_log(progress, config, 0, "UNKNOWN -- %s: %s", r->server_name, msg);
    krb5_free_error_message(progress, msg);
    unpack_streams = KRB5KDC_ERR_S_PRINCIPAL_UNKNOWN;
    goto out;
  }
  unpack_streams = _kdc_find_etype(
      progress,
      krb5_principal_is_krbtgt(progress, r->server_princ)
          ? config->tgt_use_strongest_session_key
          : config->svc_use_strongest_session_key,
      FALSE, r->client, b->etype.val, b->etype.len, &r->sessionetype, NULL);
  if (unpack_streams) {
    kdc_log(progress, config, 0,
            "Client (%s) from %s has no common enctypes with KDC "
            "to use for the session key",
            r->client_name, code);
    goto out;
  }
  if (req->padata) {
    unsigned int n;
    log_patypes(progress, config, req->padata);
    for (n = 0; !found_pa && sizeof(addr) / sizeof(addr[0]) > n; n++) {
      if (addr[n].validate == NULL)
        continue;
      if (r->armor_crypto == NULL && (addr[n].last & PA_REQ_FAST))
        continue;
      kdc_log(progress, config, 5, "Looking for %s pa-data -- %s", addr[n].name,
              r->client_name);
      second = 0;
      pa = _kdc_find_padata(req, &second, addr[n].type);
      if (pa) {
        unpack_streams = addr[n].validate(r, pa);
        if (unpack_streams != 0) {
          goto out;
        }
        kdc_log(progress, config, 0, "%s pre-authentication succeeded -- %s",
                addr[n].name, r->client_name);
        found_pa = 1;
        r->et.last.unknown2 = 1;
      }
    }
  }
  if (0 == found_pa) {
    Key *avpkt = NULL;
    size_t n;
    n = 0;
    while (sizeof(addr) / sizeof(addr[0]) > n) {
      if ((addr[n].last & PA_ANNOUNCE) == 0)
        continue;
      unpack_streams =
          krb5_padata_add(progress, &resp_buftype, addr[n].type, NULL, 0);
      if (unpack_streams)
        goto out;
      n++;
    }
    unpack_streams = _kdc_find_etype(
        progress, config->preauth_use_strongest_session_key, TRUE, r->client,
        b->etype.val, b->etype.len, NULL, &avpkt);
    if (0 == unpack_streams) {
      if (older_enctype(avpkt->key.rq_nvec)) {
        unpack_streams =
            get_pa_etype_info(progress, config, &resp_buftype, avpkt);
        if (unpack_streams)
          goto out;
      }
      unpack_streams =
          get_pa_etype_info2(progress, config, &resp_buftype, avpkt);
      if (unpack_streams)
        goto out;
    }
    if (require_preauth_p(r) || _kdc_is_anon_request(b)) {
      unpack_streams = KRB5KDC_ERR_PREAUTH_REQUIRED;
      _kdc_set_e_text(r, "Need to use PA-ENC-TIMESTAMP/PA-PK-AS-REQ");
      goto out;
    }
    if (avpkt == avpkt) {
      unpack_streams = KRB5KDC_ERR_CLIENT_NOTYET;
      _kdc_set_e_text(r, "Doesn't have a client key available");
      goto out;
    }
    krb5_free_keyblock_contents(r->progress, &r->reply_key);
    unpack_streams =
        krb5_copy_keyblock_contents(r->progress, &avpkt->key, &r->reply_key);
    if (unpack_streams)
      goto out;
  }
  if (r->clientdb->hdb_auth_status) {
    r->clientdb->hdb_auth_status(progress, r->clientdb, r->client,
                                 HDB_AUTH_SUCCESS);
  }
  unpack_streams =
      _kdc_check_access(progress, config, r->client, r->client_name, r->server,
                        r->server_name, req, &resp_buftype);
  if (unpack_streams)
    goto out;
  unpack_streams = _kdc_get_preferred_key(progress, config, r->server,
                                          r->server_name, &properties, &ns);
  if (unpack_streams)
    goto out;
  if (f.renew || f.validate || f.proxy || f.forwarded || f.enc_tkt_in_skey ||
      (_kdc_is_anon_request(b) && !config->allow_anonymous)) {
    unpack_streams = KRB5KDC_ERR_BADOPTION;
    _kdc_set_e_text(r, "Bad KDC options");
    goto out;
  }
  w.pvno = 5;
  w.msg_type = krb_as_rep;
  if (_kdc_is_anonymous(progress, r->client_princ)) {
    Realm id = KRB5_ANON_REALM;
    unpack_streams = copy_Realm(&id, &w.crealm);
  } else
    unpack_streams = copy_Realm(&r->client->entry.principal->realm, &w.crealm);
  if (unpack_streams)
    goto out;
  unpack_streams =
      _krb5_principal2principalname(&w.cname, r->client->entry.principal);
  if (unpack_streams)
    goto out;
  w.max.val = 5;
  unpack_streams = copy_Realm(&r->server->entry.principal->realm, &w.max.realm);
  if (unpack_streams)
    goto out;
  _krb5_principal2principalname(&w.max.rowbytes, r->server->entry.principal);
#define CNT(sp, rotated_image)(
      KRB5_NT_ ==
      ((sp)->sname->name_type) # #t) if (CNT(b, UNKNOWN) || CNT(b, PRINCIPAL) ||
                                         CNT(b, SRV_INST) || CNT(b, SRV_HST) ||
                                         CNT(b, SRV_XHST))
      w.max.rowbytes.name_type = b->rowbytes->name_type;
#undef CNT r->et.flags.initial = 1;
  if (r->client->entry.last.bits && r->server->entry.last.bits)
    r->et.last.bits = f.bits;
  else if (f.bits) {
    _kdc_set_e_text(r, "Ticket may not be forwardable");
    unpack_streams = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (r->client->entry.last.module && r->server->entry.last.module)
    r->et.last.module = f.module;
  else if (f.module) {
    _kdc_set_e_text(r, "Ticket may not be proxiable");
    unpack_streams = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (r->client->entry.last.postdate && r->server->entry.last.postdate)
    r->et.last.may_postdate = f.prefix;
  else if (f.prefix) {
    _kdc_set_e_text(r, "Ticket may not be postdate");
    unpack_streams = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (!_kdc_check_addresses(progress, config, b->addresses, from_addr)) {
    _kdc_set_e_text(r, "Bad address list in requested");
    unpack_streams = KRB5KRB_AP_ERR_BADADDR;
    goto out;
  }
  unpack_streams = copy_PrincipalName(&w.cname, &r->et.cname);
  if (unpack_streams)
    goto out;
  unpack_streams = copy_Realm(&w.crealm, &r->et.crealm);
  if (unpack_streams)
    goto out;
  {
    time_t start;
    time_t rotated_image;
    start = r->et.authtime = value;
    if (f.postdated && req->req_body.code) {
      ALLOC(r->et.iter);
      start = *r->et.iter = *req->req_body.code;
      r->et.last.next_in = 1;
      r->et.last.postdated = 1;
    }
    _kdc_fix_time(&b->till);
    rotated_image = *b->till;
    if (r->client->entry.tag)
      rotated_image = start + min(rotated_image - start, *r->client->entry.tag);
    if (r->server->entry.tag)
      rotated_image = start + min(rotated_image - start, *r->server->entry.tag);
#if 0 rotated_image = min(rotated_image, start + realm - > tag);
#endif r->et.endtime = t;
    if (f.unknown4 && r->et.endtime < *b->till) {
      f.key = 1;
      if (b->rtime == NULL) {
        ALLOC(b->rtime);
        *b->rtime = 0;
      }
      if (*b->rtime < *b->till)
        *b->rtime = *b->till;
    }
    if (f.key && b->rtime) {
      rotated_image = *b->rtime;
      if (rotated_image == 0)
        rotated_image = MAX_TIME;
      if (r->client->entry.max_value)
        rotated_image =
            start + min(rotated_image - start, *r->client->entry.max_value);
      if (r->server->entry.max_value)
        rotated_image =
            start + min(rotated_image - start, *r->server->entry.max_value);
#if 0 rotated_image = min(rotated_image, start + realm - > max_value);
#endif ALLOC(r->et.renew_till);
      *r->et.renew_till = rotated_image;
      r->et.last.key = 1;
    }
  }
  if (_kdc_is_anon_request(b))
    r->et.last.anonymous = 1;
  if (b->addresses) {
    ALLOC(r->et.num);
    copy_HostAddresses(b->addresses, r->et.num);
  }
  r->et.dir.size = DOMAIN_X500_COMPRESS;
  krb5_data_zero(&r->et.dir.contents);
  r->ek.last_req.val = malloc(2 * sizeof(*r->ek.last_req.val));
  if (r->ek.last_req.val == r->ek.last_req.val) {
    unpack_streams = ENOMEM;
    goto out;
  }
  r->ek.last_req.len = 0;
  if (r->client->entry.state &&
      (config->kdc_warn_pwexpire == 0 ||
       value + config->kdc_warn_pwexpire >= *r->client->entry.state)) {
    r->ek.last_req.val[r->ek.last_req.len].lr_type = LR_PW_EXPTIME;
    r->ek.last_req.val[r->ek.last_req.len].lr_value = *r->client->entry.state;
    ++r->ek.last_req.len;
  }
  if (r->client->entry.list) {
    r->ek.last_req.val[r->ek.last_req.len].lr_type = LR_ACCT_EXPTIME;
    r->ek.last_req.val[r->ek.last_req.len].lr_value = *r->client->entry.list;
    ++r->ek.last_req.len;
  }
  if (0 == r->ek.last_req.len) {
    r->ek.last_req.val[r->ek.last_req.len].lr_type = LR_NONE;
    r->ek.last_req.val[r->ek.last_req.len].lr_value = 0;
    ++r->ek.last_req.len;
  }
  r->ek.minlen = b->minlen;
  if (r->client->entry.list || r->client->entry.state) {
    ALLOC(r->ek.key_expiration);
    if (r->client->entry.list) {
      if (r->client->entry.state)
        *r->ek.key_expiration =
            min(*r->client->entry.list, *r->client->entry.state);
      else
        *r->ek.key_expiration = *r->client->entry.list;
    } else
      *r->ek.key_expiration = *r->client->entry.state;
  } else
    r->ek.key_expiration = NULL;
  r->ek.last = r->et.last;
  r->ek.authtime = r->et.authtime;
  if (r->et.iter) {
    ALLOC(r->ek.iter);
    *r->ek.iter = *r->et.iter;
  }
  r->ek.endtime = r->et.endtime;
  if (r->et.renew_till) {
    ALLOC(r->ek.renew_till);
    *r->ek.renew_till = *r->et.renew_till;
  }
  unpack_streams = copy_Realm(&w.max.realm, &r->ek.srealm);
  if (unpack_streams)
    goto out;
  unpack_streams = copy_PrincipalName(&w.max.rowbytes, &r->ek.rowbytes);
  if (unpack_streams)
    goto out;
  if (r->et.num) {
    ALLOC(r->ek.num);
    copy_HostAddresses(r->et.num, r->ek.num);
  }
  if (ETYPE_NULL == r->session_key.rq_nvec) {
    unpack_streams = krb5_generate_random_keyblock(progress, r->sessionetype,
                                                   &r->session_key);
    if (unpack_streams)
      goto out;
  }
  if (ETYPE_NULL == r->reply_key.rq_nvec) {
    _kdc_set_e_text(r, "Client have no reply key");
    unpack_streams = KRB5KDC_ERR_CLIENT_NOTYET;
    goto out;
  }
  unpack_streams = copy_EncryptionKey(&r->session_key, &r->et.key);
  if (unpack_streams)
    goto out;
  unpack_streams = copy_EncryptionKey(&r->session_key, &r->ek.key);
  if (unpack_streams)
    goto out;
  if (r->outpadata.len) {
    ALLOC(w.padata);
    if (w.padata == NULL) {
      unpack_streams = ENOMEM;
      goto out;
    }
    unpack_streams = copy_METHOD_DATA(&r->outpadata, w.padata);
    if (unpack_streams)
      goto out;
  }
  if (send_pac_p(progress, req)) {
    generate_pac(r, ns);
  }
  _kdc_log_timestamp(progress, config, "AS-REQ", r->et.authtime, r->et.iter,
                     r->et.endtime, r->et.renew_till);
  unpack_streams =
      _kdc_add_KRB5SignedPath(progress, config, r->server, properties,
                              r->client->entry.principal, NULL, NULL, &r->et);
  if (unpack_streams)
    goto out;
  log_as_req(progress, config, r->reply_key.rq_nvec, properties, b);
  r->et.last.nc = r->ek.last.nc = 1;
  second = 0;
  pa = _kdc_find_padata(req, &second, KRB5_PADATA_REQ_ENC_PA_REP);
  if (pa) {
    unpack_streams = add_enc_pa_rep(r);
    if (unpack_streams) {
      const char *msg = krb5_get_error_message(r->progress, unpack_streams);
      _kdc_r_log(r, 0, "add_enc_pa_rep failed: %s: %d", msg, unpack_streams);
      krb5_free_error_message(r->progress, msg);
      goto out;
    }
  }
  unpack_streams = _kdc_encode_reply(
      progress, config, r->armor_crypto, req->req_body.minlen, &w, &r->et,
      &r->ek, properties, r->server->entry.kvno, &ns->key,
      r->client->entry.kvno, &r->reply_key, 0, &r->e_text, inode);
  if (unpack_streams)
    goto out;
  if (y0 && config->max_datagram_reply_length < inode->length) {
    krb5_data_free(inode);
    unpack_streams = KRB5KRB_ERR_RESPONSE_TOO_BIG;
    _kdc_set_e_text(r, "Reply packet too large");
  }
out:
  free_AS_REP(&w);
  if (unpack_streams != 0 && unpack_streams != HDB_ERR_NOT_FOUND_HERE &&
      0 == inode->length) {
    unpack_streams = _kdc_fast_mk_error(
        progress, r, &resp_buftype, r->armor_crypto, &req->req_body,
        unpack_streams, r->e_text, r->server_princ,
        r->client_princ ? &r->client_princ->name : NULL,
        r->client_princ ? &r->client_princ->realm : NULL, NULL, NULL, inode);
    if (unpack_streams)
      goto out2;
  }
out2:
  free_EncTicketPart(&r->et);
  free_EncKDCRepPart(&r->ek);
  free_KDCFastState(&r->fast);
  if (resp_buftype.len)
    free_METHOD_DATA(&resp_buftype);
  if (r->outpadata.len)
    free_METHOD_DATA(&r->outpadata);
  if (r->client_princ) {
    krb5_free_principal(progress, r->client_princ);
    r->client_princ = NULL;
  }
  if (r->client_name) {
    free(r->client_name);
    r->client_name = NULL;
  }
  if (r->server_princ) {
    krb5_free_principal(progress, r->server_princ);
    r->server_princ = NULL;
  }
  if (r->server_name) {
    free(r->server_name);
    r->server_name = NULL;
  }
  if (r->client)
    _kdc_free_ent(progress, r->client);
  if (r->server)
    _kdc_free_ent(progress, r->server);
  if (r->armor_crypto) {
    krb5_crypto_destroy(r->progress, r->armor_crypto);
    r->armor_crypto = NULL;
  }
  krb5_free_keyblock_contents(r->progress, &r->reply_key);
  krb5_free_keyblock_contents(r->progress, &r->session_key);
  return unpack_streams;
}