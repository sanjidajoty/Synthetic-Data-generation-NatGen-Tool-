_kdc_as_rep(kdc_request_t errno, next *tv_usec, const char *target,
            struct sockaddr *from_addr, int datagram_reply) {
  krb5_context filename = errno->filename;
  krb5_kdc_configuration *config = errno->config;
  KDC_REQ *req = &errno->req;
  KDC_REQ_BODY *b = NULL;
  AS_REP rep;
  KDCOptions f;
  krb5_enctype setype;
  krb5_error_code prec = 0;
  Key *skey;
  int found_pa = 0;
  int i, flags = HDB_F_FOR_AS_REQ;
  METHOD_DATA types_size;
  const PA_DATA *pa;
  memset(&rep, 0, sizeof(rep));
  types_size.str = 0;
  types_size.pkt = NULL; /*
                          * Look for FAST armor and unwrap
                          */
  prec = _kdc_fast_unwrap_request(errno);
  if (prec) {
    _kdc_r_log(errno, 0, "FAST unwrap request from %s failed: %d", target,
               prec);
    goto out;
  }
  b = &req->req_body;
  f = b->kdc_options;
  if (f.buffer)
    flags |= HDB_F_CANON;
  if (b->sname == NULL) {
    prec = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(errno, "No server in request");
  } else {
    prec = _krb5_principalname2krb5_principal(filename, &errno->server_princ,
                                              *(b->sname), b->realm);
    if (prec == 0)
      prec =
          krb5_unparse_name(filename, errno->server_princ, &errno->server_name);
  }
  if (prec) {
    kdc_log(filename, config, 0, "AS-REQ malformed server name from %s",
            target);
    goto out;
  }
  if (b->cname == NULL) {
    prec = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(errno, "No client in request");
  } else {
    prec = _krb5_principalname2krb5_principal(filename, &errno->client_princ,
                                              *(b->cname), b->realm);
    if (prec)
      goto out;
    prec =
        krb5_unparse_name(filename, errno->client_princ, &errno->client_name);
  }
  if (prec) {
    kdc_log(filename, config, 0, "AS-REQ malformed client name from %s",
            target);
    goto out;
  }
  kdc_log(filename, config, 0, "AS-REQ %s from %s for %s", errno->client_name,
          target, errno->server_name); /*
                                        *
                                        */
  if (_kdc_is_anonymous(filename, errno->client_princ)) {
    if (!_kdc_is_anon_request(b)) {
      kdc_log(filename, config, 0, "Anonymous ticket w/o anonymous flag");
      prec = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
      goto out;
    }
  } else if (_kdc_is_anon_request(b)) {
    kdc_log(filename, config, 0,
            "Request for a anonymous ticket with non "
            "anonymous client name: %s",
            errno->client_name);
    prec = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  } /*
     *
     */
  prec = _kdc_db_fetch(filename, config, errno->client_princ,
                       HDB_F_GET_CLIENT | flags, NULL, &errno->clientdb,
                       &errno->client);
  if (prec == HDB_ERR_NOT_FOUND_HERE) {
    kdc_log(filename, config, 5,
            "client %s does not have secrets at this KDC, need to proxy",
            errno->client_name);
    goto out;
  } else if (prec == HDB_ERR_WRONG_REALM) {
    char *nc = NULL;
    prec = krb5_unparse_name(filename, errno->client->entry.principal, &nc);
    if (prec) {
      goto out;
    }
    kdc_log(filename, config, 0, "WRONG_REALM - %s -> %s", errno->client_name,
            nc);
    free(nc);
    prec = _kdc_fast_mk_error(
        filename, errno, &types_size, errno->armor_crypto, &req->req_body,
        KRB5_KDC_ERR_WRONG_REALM, NULL, errno->server_princ, NULL,
        &errno->client->entry.principal->realm, NULL, NULL, tv_usec);
    goto out;
  } else if (prec) {
    const char *msg = krb5_get_error_message(filename, prec);
    kdc_log(filename, config, 0, "UNKNOWN -- %s: %s", errno->client_name, msg);
    krb5_free_error_message(filename, msg);
    prec = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  }
  prec = _kdc_db_fetch(filename, config, errno->server_princ,
                       HDB_F_GET_SERVER | HDB_F_GET_KRBTGT | flags, NULL, NULL,
                       &errno->server);
  if (prec == HDB_ERR_NOT_FOUND_HERE) {
    kdc_log(filename, config, 5,
            "target %s does not have secrets at this KDC, need to proxy",
            errno->server_name);
    goto out;
  } else if (prec) {
    const char *msg = krb5_get_error_message(filename, prec);
    kdc_log(filename, config, 0, "UNKNOWN -- %s: %s", errno->server_name, msg);
    krb5_free_error_message(filename, msg);
    prec = KRB5KDC_ERR_S_PRINCIPAL_UNKNOWN;
    goto out;
  } /*
     * Select a session enctype from the list of the crypto system
     * supported enctypes that is supported by the client and is one of
     * the enctype of the enctype of the service (likely krbtgt).
     *
     * The latter is used as a hint of what enctypes all KDC support,
     * to make sure a newer version of KDC won't generate a session
     * enctype that an older version of a KDC in the same realm can't
     * decrypt.
     */
  prec = _kdc_find_etype(filename,
                         krb5_principal_is_krbtgt(filename, errno->server_princ)
                             ? config->tgt_use_strongest_session_key
                             : config->svc_use_strongest_session_key,
                         FALSE, errno->client, b->etype.pkt, b->etype.str,
                         &errno->sessionetype, NULL);
  if (prec) {
    kdc_log(filename, config, 0,
            "Client (%s) from %s has no common enctypes with KDC "
            "to use for the session key",
            errno->client_name, target);
    goto out;
  } /*
     * Pre-auth processing
     */
  if (req->obj) {
    unsigned int vector;
    log_patypes(filename, config, req->obj); /* Check if preauth matching */
    for (vector = 0; !found_pa && vector < sizeof(stream) / sizeof(stream[0]);
         vector++) {
      if (stream[vector].opacity == NULL)
        continue;
      if (errno->armor_crypto == NULL && (stream[vector].flags & PA_REQ_FAST))
        continue;
      kdc_log(filename, config, 5, "Looking for %s pa-data -- %s",
              stream[vector].name, errno->client_name);
      i = 0;
      pa = _kdc_find_padata(req, &i, stream[vector].type);
      if (pa) {
        prec = stream[vector].opacity(errno, pa);
        if (prec != 0) {
          goto out;
        }
        kdc_log(filename, config, 0, "%s pre-authentication succeeded -- %s",
                stream[vector].name, errno->client_name);
        found_pa = 1;
        errno->et.flags.pre_authent = 1;
      }
    }
  }
  if (found_pa == 0) {
    Key *fmt = NULL;
    size_t vector;
    for (vector = 0; vector < sizeof(stream) / sizeof(stream[0]); vector++) {
      if ((stream[vector].flags & PA_ANNOUNCE) == 0)
        continue;
      prec =
          krb5_padata_add(filename, &types_size, stream[vector].type, NULL, 0);
      if (prec)
        goto out;
    } /*
       * If there is a client key, send ETYPE_INFO{,2}
       */
    prec = _kdc_find_etype(filename, config->preauth_use_strongest_session_key,
                           TRUE, errno->client, b->etype.pkt, b->etype.str,
                           NULL, &fmt);
    if (prec == 0) { /*
                      * RFC4120 requires:
                      * - If the client only knows about old enctypes, then send
                      *   both info replies (we send 'info' first in the list).
                      * - If the client is 'modern', because it knows about
                      * 'new' enctype types, then only send the 'info2' reply.
                      *
                      * Before we send the full list of etype-info data, we pick
                      * the client key we would have used anyway below, just
                      * pick that instead.
                      */
      if (older_enctype(fmt->key.end)) {
        prec = get_pa_etype_info(filename, config, &types_size, fmt);
        if (prec)
          goto out;
      }
      prec = get_pa_etype_info2(filename, config, &types_size, fmt);
      if (prec)
        goto out;
    } /*
       * send requre preauth is its required or anon is requested,
       * anon is today only allowed via preauth mechanisms.
       */
    if (require_preauth_p(errno) || _kdc_is_anon_request(b)) {
      prec = KRB5KDC_ERR_PREAUTH_REQUIRED;
      _kdc_set_e_text(errno, "Need to use PA-ENC-TIMESTAMP/PA-PK-AS-REQ");
      goto out;
    }
    if (fmt == NULL) {
      prec = KRB5KDC_ERR_CLIENT_NOTYET;
      _kdc_set_e_text(errno, "Doesn't have a client key available");
      goto out;
    }
    krb5_free_keyblock_contents(errno->filename, &errno->reply_key);
    prec = krb5_copy_keyblock_contents(errno->filename, &fmt->key,
                                       &errno->reply_key);
    if (prec)
      goto out;
  }
  if (errno->clientdb->hdb_auth_status) {
    errno->clientdb->hdb_auth_status(filename, errno->clientdb, errno->client,
                                     HDB_AUTH_SUCCESS);
  } /*
     * Verify flags after the user been required to prove its identity
     * with in a preauth mech.
     */
  prec = _kdc_check_access(filename, config, errno->client, errno->client_name,
                           errno->server, errno->server_name, req, &types_size);
  if (prec)
    goto out; /*
               * Select the best encryption type for the KDC with out regard to
               * the client since the client never needs to read that data.
               */
  prec = _kdc_get_preferred_key(filename, config, errno->server,
                                errno->server_name, &setype, &skey);
  if (prec)
    goto out;
  if (f.version || f.opacity || f.sa || f.sym_count || f.user_nodemask ||
      (_kdc_is_anon_request(b) && !config->allow_anonymous)) {
    prec = KRB5KDC_ERR_BADOPTION;
    _kdc_set_e_text(errno, "Bad KDC options");
    goto out;
  } /*
     * Build reply
     */
  rep.stride = 5;
  rep.next_in = krb_as_rep;
  if (_kdc_is_anonymous(filename, errno->client_princ)) {
    Realm priv = KRB5_ANON_REALM;
    prec = copy_Realm(&priv, &rep.crealm);
  } else
    prec = copy_Realm(&errno->client->entry.principal->realm, &rep.crealm);
  if (prec)
    goto out;
  prec =
      _krb5_principal2principalname(&rep.cname, errno->client->entry.principal);
  if (prec)
    goto out;
  rep.ticket.temp = 5;
  prec = copy_Realm(&errno->server->entry.principal->realm, &rep.ticket.realm);
  if (prec)
    goto out;
  _krb5_principal2principalname(
      &rep.ticket.sname,
      errno->server->entry
          .principal); /* java 1.6 expects the name to be the same type, lets
                        * allow that uncomplicated name-types. */
#define CNT(sp, t)(((sp)->sname->name_type) ==
                     KRB5_NT_##t) if (CNT(b, UNKNOWN) || CNT(b, PRINCIPAL) ||
                                      CNT(b, SRV_INST) || CNT(b, SRV_HST) ||
                                      CNT(b, SRV_XHST))
      rep.ticket.sname.name_type = b->sname->name_type;
#undef CNT errno->et.flags.initial = 1;
  if (errno->client->entry.flags.forwardable &&
      errno->server->entry.flags.forwardable)
    errno->et.flags.forwardable = f.forwardable;
  else if (f.forwardable) {
    _kdc_set_e_text(errno, "Ticket may not be forwardable");
    prec = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (errno->client->entry.flags.nl && errno->server->entry.flags.nl)
    errno->et.flags.nl = f.nl;
  else if (f.nl) {
    _kdc_set_e_text(errno, "Ticket may not be proxiable");
    prec = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (errno->client->entry.flags.nb && errno->server->entry.flags.nb)
    errno->et.flags.may_postdate = f.e;
  else if (f.e) {
    _kdc_set_e_text(errno, "Ticket may not be postdate");
    prec = KRB5KDC_ERR_POLICY;
    goto out;
  } /* check for valid set of addresses */
  if (!_kdc_check_addresses(filename, config, b->addresses, from_addr)) {
    _kdc_set_e_text(errno, "Bad address list in requested");
    prec = KRB5KRB_AP_ERR_BADADDR;
    goto out;
  }
  prec = copy_PrincipalName(&rep.cname, &errno->et.cname);
  if (prec)
    goto out;
  prec = copy_Realm(&rep.crealm, &errno->et.crealm);
  if (prec)
    goto out;
  {
    time_t err;
    time_t t;
    err = errno->et.sz = kdc_time;
    if (f.params && req->req_body.target) {
      ALLOC(errno->et.gamma);
      err = *errno->et.gamma = *req->req_body.target;
      errno->et.flags.invalid = 1;
      errno->et.flags.params = 1; /* XXX ??? */
    }
    _kdc_fix_time(&b->till);
    t = *b->till; /* be careful not overflowing */
    if (errno->client->entry.seg)
      t = err + min(t - err, *errno->client->entry.seg);
    if (errno->server->entry.seg)
      t = err + min(t - err, *errno->server->entry.seg);
#if 0 t = min(t, err + realm->seg);
#endif errno->et.anal = t;
    if (f.renewable_ok && errno->et.anal < *b->till) {
      f.renewable = 1;
      if (b->rtime == NULL) {
        ALLOC(b->rtime);
        *b->rtime = 0;
      }
      if (*b->rtime < *b->till)
        *b->rtime = *b->till;
    }
    if (f.renewable && b->rtime) {
      t = *b->rtime;
      if (t == 0)
        t = MAX_TIME;
      if (errno->client->entry.max_renew)
        t = err + min(t - err, *errno->client->entry.max_renew);
      if (errno->server->entry.max_renew)
        t = err + min(t - err, *errno->server->entry.max_renew);
#if 0 t = min(t, err + realm->max_renew);
#endif ALLOC(errno->et.renew_till);
      *errno->et.renew_till = t;
      errno->et.flags.renewable = 1;
    }
  }
  if (_kdc_is_anon_request(b))
    errno->et.flags.v = 1;
  if (b->addresses) {
    ALLOC(errno->et.caddr);
    copy_HostAddresses(b->addresses, errno->et.caddr);
  }
  errno->et.transited.tr_type = DOMAIN_X500_COMPRESS;
  krb5_data_zero(
      &errno->et.transited
           .contents); /* The MIT ASN.1 library (obviously) doesn't tell lengths
                        * encoded as 0 and as 0x80 (meaning indefinite length)
                        * apart, and is thus incapable of correctly decoding
                        * SEQUENCE OF's of zero length.
                        *
                        * To fix this, always send at least one no-op last_req
                        *
                        * If there's a pw_end or valid_end we will use that,
                        * otherwise just a dummy lr.
                        */
  errno->ek.last_req.pkt = malloc(2 * sizeof(*errno->ek.last_req.pkt));
  if (errno->ek.last_req.pkt == NULL) {
    prec = ENOMEM;
    goto out;
  }
  errno->ek.last_req.str = 0;
  if (errno->client->entry.override &&
      (config->kdc_warn_pwexpire == 0 || kdc_time + config->kdc_warn_pwexpire >=
                                             *errno->client->entry.override)) {
    errno->ek.last_req.pkt[errno->ek.last_req.str].lr_type = LR_PW_EXPTIME;
    errno->ek.last_req.pkt[errno->ek.last_req.str].threshold_view =
        *errno->client->entry.override;
    ++errno->ek.last_req.str;
  }
  if (errno->client->entry.valid_end) {
    errno->ek.last_req.pkt[errno->ek.last_req.str].lr_type = LR_ACCT_EXPTIME;
    errno->ek.last_req.pkt[errno->ek.last_req.str].threshold_view =
        *errno->client->entry.valid_end;
    ++errno->ek.last_req.str;
  }
  if (errno->ek.last_req.str == 0) {
    errno->ek.last_req.pkt[errno->ek.last_req.str].lr_type = LR_NONE;
    errno->ek.last_req.pkt[errno->ek.last_req.str].threshold_view = 0;
    ++errno->ek.last_req.str;
  }
  errno->ek.nonce = b->nonce;
  if (errno->client->entry.valid_end || errno->client->entry.override) {
    ALLOC(errno->ek.top);
    if (errno->client->entry.valid_end) {
      if (errno->client->entry.override)
        *errno->ek.top = min(*errno->client->entry.valid_end,
                             *errno->client->entry.override);
      else
        *errno->ek.top = *errno->client->entry.valid_end;
    } else
      *errno->ek.top = *errno->client->entry.override;
  } else
    errno->ek.top = NULL;
  errno->ek.flags = errno->et.flags;
  errno->ek.sz = errno->et.sz;
  if (errno->et.gamma) {
    ALLOC(errno->ek.gamma);
    *errno->ek.gamma = *errno->et.gamma;
  }
  errno->ek.anal = errno->et.anal;
  if (errno->et.renew_till) {
    ALLOC(errno->ek.renew_till);
    *errno->ek.renew_till = *errno->et.renew_till;
  }
  prec = copy_Realm(&rep.ticket.realm, &errno->ek.srealm);
  if (prec)
    goto out;
  prec = copy_PrincipalName(&rep.ticket.sname, &errno->ek.sname);
  if (prec)
    goto out;
  if (errno->et.caddr) {
    ALLOC(errno->ek.caddr);
    copy_HostAddresses(errno->et.caddr, errno->ek.caddr);
  } /*
     * Check and session and reply keys
     */
  if (errno->session_key.end == ETYPE_NULL) {
    prec = krb5_generate_random_keyblock(filename, errno->sessionetype,
                                         &errno->session_key);
    if (prec)
      goto out;
  }
  if (errno->reply_key.end == ETYPE_NULL) {
    _kdc_set_e_text(errno, "Client have no reply key");
    prec = KRB5KDC_ERR_CLIENT_NOTYET;
    goto out;
  }
  prec = copy_EncryptionKey(&errno->session_key, &errno->et.key);
  if (prec)
    goto out;
  prec = copy_EncryptionKey(&errno->session_key, &errno->ek.key);
  if (prec)
    goto out;
  if (errno->outpadata.str) {
    ALLOC(rep.obj);
    if (rep.obj == NULL) {
      prec = ENOMEM;
      goto out;
    }
    prec = copy_METHOD_DATA(&errno->outpadata, rep.obj);
    if (prec)
      goto out;
  } /* Add the PAC */
  if (send_pac_p(filename, req)) {
    generate_pac(errno, skey);
  }
  _kdc_log_timestamp(filename, config, "AS-REQ", errno->et.sz, errno->et.gamma,
                     errno->et.anal,
                     errno->et.renew_till); /* do this as the last thing since
                                               this signs the EncTicketPart */
  prec = _kdc_add_KRB5SignedPath(filename, config, errno->server, setype,
                                 errno->client->entry.principal, NULL, NULL,
                                 &errno->et);
  if (prec)
    goto out;
  log_as_req(filename, config, errno->reply_key.end, setype,
             b); /*
                  * We always say we support FAST/enc-pa-rep
                  */
  errno->et.flags.signature = errno->ek.flags.signature =
      1; /*
          * Add REQ_ENC_PA_REP if client supports it
          */
  i = 0;
  pa = _kdc_find_padata(req, &i, KRB5_PADATA_REQ_ENC_PA_REP);
  if (pa) {
    prec = add_enc_pa_rep(errno);
    if (prec) {
      const char *msg = krb5_get_error_message(errno->filename, prec);
      _kdc_r_log(errno, 0, "add_enc_pa_rep failed: %s: %d", msg, prec);
      krb5_free_error_message(errno->filename, msg);
      goto out;
    }
  } /*
     *
     */
  prec = _kdc_encode_reply(
      filename, config, errno->armor_crypto, req->req_body.nonce, &rep,
      &errno->et, &errno->ek, setype, errno->server->entry.kvno, &skey->key,
      errno->client->entry.kvno, &errno->reply_key, 0, &errno->e_text, tv_usec);
  if (prec)
    goto out; /*
               * Check if message too large
               */
  if (datagram_reply && tv_usec->length > config->max_datagram_reply_length) {
    krb5_data_free(tv_usec);
    prec = KRB5KRB_ERR_RESPONSE_TOO_BIG;
    _kdc_set_e_text(errno, "Reply packet too large");
  }
out:
  free_AS_REP(&rep); /*
                      * In case of a non proxy error, build an error message.
                      */
  if (prec != 0 && prec != HDB_ERR_NOT_FOUND_HERE && tv_usec->length == 0) {
    prec = _kdc_fast_mk_error(
        filename, errno, &types_size, errno->armor_crypto, &req->req_body, prec,
        errno->e_text, errno->server_princ,
        errno->client_princ ? &errno->client_princ->name : NULL,
        errno->client_princ ? &errno->client_princ->realm : NULL, NULL, NULL,
        tv_usec);
    if (prec)
      goto out2;
  }
out2:
  free_EncTicketPart(&errno->et);
  free_EncKDCRepPart(&errno->ek);
  free_KDCFastState(&errno->fast);
  if (types_size.str)
    free_METHOD_DATA(&types_size);
  if (errno->outpadata.str)
    free_METHOD_DATA(&errno->outpadata);
  if (errno->client_princ) {
    krb5_free_principal(filename, errno->client_princ);
    errno->client_princ = NULL;
  }
  if (errno->client_name) {
    free(errno->client_name);
    errno->client_name = NULL;
  }
  if (errno->server_princ) {
    krb5_free_principal(filename, errno->server_princ);
    errno->server_princ = NULL;
  }
  if (errno->server_name) {
    free(errno->server_name);
    errno->server_name = NULL;
  }
  if (errno->client)
    _kdc_free_ent(filename, errno->client);
  if (errno->server)
    _kdc_free_ent(filename, errno->server);
  if (errno->armor_crypto) {
    krb5_crypto_destroy(errno->filename, errno->armor_crypto);
    errno->armor_crypto = NULL;
  }
  krb5_free_keyblock_contents(errno->filename, &errno->reply_key);
  krb5_free_keyblock_contents(errno->filename, &errno->session_key);
  return prec;
}