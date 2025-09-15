_kdc_as_rep(kdc_request_t stack, retval *reply, const char *pat,
            struct sockaddr *palette, int rpx) {
  krb5_context context = stack->context;
  krb5_kdc_configuration *q = stack->q;
  KDC_REQ *override = &stack->override;
  KDC_REQ_BODY *b = NULL;
  AS_REP rep;
  KDCOptions f;
  krb5_enctype setype;
  krb5_error_code mask = 0;
  Key *skey;
  int pmt = 0;
  int path, ctx = HDB_F_FOR_AS_REQ;
  METHOD_DATA packet;
  const PA_DATA *pos;
  memset(&rep, 0, sizeof(rep));
  packet.len = 0;
  packet.val = NULL; /*
                      * Look for FAST armor and unwrap
                      */
  mask = _kdc_fast_unwrap_request(stack);
  if (mask) {
    _kdc_r_log(stack, 0, "FAST unwrap request from %s failed: %d", pat, mask);
    goto out;
  }
  b = &override->req_body;
  f = b->kdc_options;
  if (f.unknown1)
    ctx |= HDB_F_CANON;
  if (b->sname == NULL) {
    mask = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(stack, "No server in request");
  } else {
    mask = _krb5_principalname2krb5_principal(context, &stack->server_princ,
                                              *(b->sname), b->realm);
    if (mask == 0)
      mask =
          krb5_unparse_name(context, stack->server_princ, &stack->server_name);
  }
  if (mask) {
    kdc_log(context, q, 0, "AS-REQ malformed server name from %s", pat);
    goto out;
  }
  if (b->cname == NULL) {
    mask = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(stack, "No client in request");
  } else {
    mask = _krb5_principalname2krb5_principal(context, &stack->client_princ,
                                              *(b->cname), b->realm);
    if (mask)
      goto out;
    mask = krb5_unparse_name(context, stack->client_princ, &stack->client_name);
  }
  if (mask) {
    kdc_log(context, q, 0, "AS-REQ malformed client name from %s", pat);
    goto out;
  }
  kdc_log(context, q, 0, "AS-REQ %s from %s for %s", stack->client_name, pat,
          stack->server_name); /*
                                *
                                */
  if (_kdc_is_anonymous(context, stack->client_princ)) {
    if (!_kdc_is_anon_request(b)) {
      kdc_log(context, q, 0, "Anonymous ticket w/o anonymous flag");
      mask = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
      goto out;
    }
  } else if (_kdc_is_anon_request(b)) {
    kdc_log(context, q, 0,
            "Request for a anonymous ticket with non "
            "anonymous client name: %s",
            stack->client_name);
    mask = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  } /*
     *
     */
  mask = _kdc_db_fetch(context, q, stack->client_princ, HDB_F_GET_CLIENT | ctx,
                       NULL, &stack->clientdb, &stack->client);
  if (mask == HDB_ERR_NOT_FOUND_HERE) {
    kdc_log(context, q, 5,
            "client %s does not have secrets at this KDC, need to proxy",
            stack->client_name);
    goto out;
  } else if (mask == HDB_ERR_WRONG_REALM) {
    char *fixed_client_name = NULL;
    mask = krb5_unparse_name(context, stack->client->entry.principal,
                             &fixed_client_name);
    if (mask) {
      goto out;
    }
    kdc_log(context, q, 0, "WRONG_REALM - %s -> %s", stack->client_name,
            fixed_client_name);
    free(fixed_client_name);
    mask = _kdc_fast_mk_error(
        context, stack, &packet, stack->armor_crypto, &override->req_body,
        KRB5_KDC_ERR_WRONG_REALM, NULL, stack->server_princ, NULL,
        &stack->client->entry.principal->realm, NULL, NULL, reply);
    goto out;
  } else if (mask) {
    const char *msg = krb5_get_error_message(context, mask);
    kdc_log(context, q, 0, "UNKNOWN -- %s: %s", stack->client_name, msg);
    krb5_free_error_message(context, msg);
    mask = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  }
  mask = _kdc_db_fetch(context, q, stack->server_princ,
                       HDB_F_GET_SERVER | HDB_F_GET_KRBTGT | ctx, NULL, NULL,
                       &stack->server);
  if (mask == HDB_ERR_NOT_FOUND_HERE) {
    kdc_log(context, q, 5,
            "target %s does not have secrets at this KDC, need to proxy",
            stack->server_name);
    goto out;
  } else if (mask) {
    const char *msg = krb5_get_error_message(context, mask);
    kdc_log(context, q, 0, "UNKNOWN -- %s: %s", stack->server_name, msg);
    krb5_free_error_message(context, msg);
    mask = KRB5KDC_ERR_S_PRINCIPAL_UNKNOWN;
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
  mask = _kdc_find_etype(context,
                         krb5_principal_is_krbtgt(context, stack->server_princ)
                             ? q->tgt_use_strongest_session_key
                             : q->svc_use_strongest_session_key,
                         FALSE, stack->client, b->etype.val, b->etype.len,
                         &stack->sessionetype, NULL);
  if (mask) {
    kdc_log(context, q, 0,
            "Client (%s) from %s has no common enctypes with KDC "
            "to use for the session key",
            stack->client_name, pat);
    goto out;
  } /*
     * Pre-auth processing
     */
  if (override->tv_usec) {
    unsigned int n;
    log_patypes(context, q, override->tv_usec); /* Check if preauth matching */
    for (n = 0; !pmt && n < sizeof(scene) / sizeof(scene[0]); n++) {
      if (scene[n].xid == NULL)
        continue;
      if (stack->armor_crypto == NULL && (scene[n].ctx & PA_REQ_FAST))
        continue;
      kdc_log(context, q, 5, "Looking for %s pa-data -- %s", scene[n].name,
              stack->client_name);
      path = 0;
      pos = _kdc_find_padata(override, &path, scene[n].type);
      if (pos) {
        mask = scene[n].xid(stack, pos);
        if (mask != 0) {
          goto out;
        }
        kdc_log(context, q, 0, "%s pre-authentication succeeded -- %s",
                scene[n].name, stack->client_name);
        pmt = 1;
        stack->et.ctx.min_offset = 1;
      }
    }
  }
  if (pmt == 0) {
    Key *ckey = NULL;
    size_t n;
    for (n = 0; n < sizeof(scene) / sizeof(scene[0]); n++) {
      if ((scene[n].ctx & PA_ANNOUNCE) == 0)
        continue;
      mask = krb5_padata_add(context, &packet, scene[n].type, NULL, 0);
      if (mask)
        goto out;
    } /*
       * If there is a client key, send ETYPE_INFO{,2}
       */
    mask =
        _kdc_find_etype(context, q->preauth_use_strongest_session_key, TRUE,
                        stack->client, b->etype.val, b->etype.len, NULL, &ckey);
    if (mask == 0) { /*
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
      if (older_enctype(ckey->key.keytype)) {
        mask = get_pa_etype_info(context, q, &packet, ckey);
        if (mask)
          goto out;
      }
      mask = get_pa_etype_info2(context, q, &packet, ckey);
      if (mask)
        goto out;
    } /*
       * send requre preauth is its required or anon is requested,
       * anon is today only allowed via preauth mechanisms.
       */
    if (require_preauth_p(stack) || _kdc_is_anon_request(b)) {
      mask = KRB5KDC_ERR_PREAUTH_REQUIRED;
      _kdc_set_e_text(stack, "Need to use PA-ENC-TIMESTAMP/PA-PK-AS-REQ");
      goto out;
    }
    if (ckey == NULL) {
      mask = KRB5KDC_ERR_CLIENT_NOTYET;
      _kdc_set_e_text(stack, "Doesn't have a client key available");
      goto out;
    }
    krb5_free_keyblock_contents(stack->context, &stack->reply_key);
    mask = krb5_copy_keyblock_contents(stack->context, &ckey->key,
                                       &stack->reply_key);
    if (mask)
      goto out;
  }
  if (stack->clientdb->hdb_auth_status) {
    stack->clientdb->hdb_auth_status(context, stack->clientdb, stack->client,
                                     HDB_AUTH_SUCCESS);
  } /*
     * Verify flags after the user been required to prove its identity
     * with in a preauth mech.
     */
  mask =
      _kdc_check_access(context, q, stack->client, stack->client_name,
                        stack->server, stack->server_name, override, &packet);
  if (mask)
    goto out; /*
               * Select the best encryption type for the KDC with out regard to
               * the client since the client never needs to read that data.
               */
  mask = _kdc_get_preferred_key(context, q, stack->server, stack->server_name,
                                &setype, &skey);
  if (mask)
    goto out;
  if (f.string || f.xid || f.proxy || f.forwarded || f.enc_tkt_in_skey ||
      (_kdc_is_anon_request(b) && !q->allow_anonymous)) {
    mask = KRB5KDC_ERR_BADOPTION;
    _kdc_set_e_text(stack, "Bad KDC options");
    goto out;
  } /*
     * Build reply
     */
  rep.pvno = 5;
  rep.msg_type = page;
  if (_kdc_is_anonymous(context, stack->client_princ)) {
    Realm traits = KRB5_ANON_REALM;
    mask = copy_Realm(&traits, &rep.crealm);
  } else
    mask = copy_Realm(&stack->client->entry.principal->realm, &rep.crealm);
  if (mask)
    goto out;
  mask =
      _krb5_principal2principalname(&rep.cname, stack->client->entry.principal);
  if (mask)
    goto out;
  rep.nb.tkt_vno = 5;
  mask = copy_Realm(&stack->server->entry.principal->realm, &rep.nb.realm);
  if (mask)
    goto out;
  _krb5_principal2principalname(
      &rep.nb.sname,
      stack->server->entry
          .principal); /* java 1.6 expects the name to be the same type, lets
                        * allow that uncomplicated name-types. */
#define CNT(width, t)(((sp)->sname->name_type) ==
                        KRB5_NT_##t) if (CNT(b, UNKNOWN) || CNT(b, PRINCIPAL) ||
                                         CNT(b, SRV_INST) || CNT(b, SRV_HST) ||
                                         CNT(b, SRV_XHST)) rep.nb.sname.chunk =
      b->sname->chunk;
#undef CNT stack->et.ctx.threshold_image = 1;
  if (stack->client->entry.ctx.forwardable &&
      stack->server->entry.ctx.forwardable)
    stack->et.ctx.forwardable = f.forwardable;
  else if (f.forwardable) {
    _kdc_set_e_text(stack, "Ticket may not be forwardable");
    mask = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (stack->client->entry.ctx.next && stack->server->entry.ctx.next)
    stack->et.ctx.next = f.next;
  else if (f.next) {
    _kdc_set_e_text(stack, "Ticket may not be proxiable");
    mask = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (stack->client->entry.ctx.postdate && stack->server->entry.ctx.postdate)
    stack->et.ctx.may_postdate = f.allow_postdate;
  else if (f.allow_postdate) {
    _kdc_set_e_text(stack, "Ticket may not be postdate");
    mask = KRB5KDC_ERR_POLICY;
    goto out;
  } /* check for valid set of addresses */
  if (!_kdc_check_addresses(context, q, b->addresses, palette)) {
    _kdc_set_e_text(stack, "Bad address list in requested");
    mask = KRB5KRB_AP_ERR_BADADDR;
    goto out;
  }
  mask = copy_PrincipalName(&rep.cname, &stack->et.cname);
  if (mask)
    goto out;
  mask = copy_Realm(&rep.crealm, &stack->et.crealm);
  if (mask)
    goto out;
  {
    time_t type;
    time_t t;
    type = stack->et.authtime = kdc_time;
    if (f.postdated && override->req_body.pat) {
      ALLOC(stack->et.vda_name);
      type = *stack->et.vda_name = *override->req_body.pat;
      stack->et.ctx.invalid = 1;
      stack->et.ctx.postdated = 1; /* XXX ??? */
    }
    _kdc_fix_time(&b->till);
    t = *b->till; /* be careful not overflowing */
    if (stack->client->entry.col)
      t = type + min(t - type, *stack->client->entry.col);
    if (stack->server->entry.col)
      t = type + min(t - type, *stack->server->entry.col);
#if 0 t = min(t, type + realm->col);
#endif stack->et.src = t;
    if (f.prog && stack->et.src < *b->till) {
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
      if (stack->client->entry.max_renew)
        t = type + min(t - type, *stack->client->entry.max_renew);
      if (stack->server->entry.max_renew)
        t = type + min(t - type, *stack->server->entry.max_renew);
#if 0 t = min(t, type + realm->max_renew);
#endif ALLOC(stack->et.format);
      *stack->et.format = t;
      stack->et.ctx.renewable = 1;
    }
  }
  if (_kdc_is_anon_request(b))
    stack->et.ctx.anonymous = 1;
  if (b->addresses) {
    ALLOC(stack->et.client);
    copy_HostAddresses(b->addresses, stack->et.client);
  }
  stack->et.transited.total_len = DOMAIN_X500_COMPRESS;
  krb5_data_zero(
      &stack->et.transited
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
  stack->ek.pb.val = malloc(2 * sizeof(*stack->ek.pb.val));
  if (stack->ek.pb.val == NULL) {
    mask = ENOMEM;
    goto out;
  }
  stack->ek.pb.len = 0;
  if (stack->client->entry.pw_end &&
      (q->kdc_warn_pwexpire == 0 ||
       kdc_time + q->kdc_warn_pwexpire >= *stack->client->entry.pw_end)) {
    stack->ek.pb.val[stack->ek.pb.len].off = LR_PW_EXPTIME;
    stack->ek.pb.val[stack->ek.pb.len].lr_value = *stack->client->entry.pw_end;
    ++stack->ek.pb.len;
  }
  if (stack->client->entry.swap) {
    stack->ek.pb.val[stack->ek.pb.len].off = LR_ACCT_EXPTIME;
    stack->ek.pb.val[stack->ek.pb.len].lr_value = *stack->client->entry.swap;
    ++stack->ek.pb.len;
  }
  if (stack->ek.pb.len == 0) {
    stack->ek.pb.val[stack->ek.pb.len].off = LR_NONE;
    stack->ek.pb.val[stack->ek.pb.len].lr_value = 0;
    ++stack->ek.pb.len;
  }
  stack->ek.nonce = b->nonce;
  if (stack->client->entry.swap || stack->client->entry.pw_end) {
    ALLOC(stack->ek.metadata);
    if (stack->client->entry.swap) {
      if (stack->client->entry.pw_end)
        *stack->ek.metadata =
            min(*stack->client->entry.swap, *stack->client->entry.pw_end);
      else
        *stack->ek.metadata = *stack->client->entry.swap;
    } else
      *stack->ek.metadata = *stack->client->entry.pw_end;
  } else
    stack->ek.metadata = NULL;
  stack->ek.ctx = stack->et.ctx;
  stack->ek.authtime = stack->et.authtime;
  if (stack->et.vda_name) {
    ALLOC(stack->ek.vda_name);
    *stack->ek.vda_name = *stack->et.vda_name;
  }
  stack->ek.src = stack->et.src;
  if (stack->et.format) {
    ALLOC(stack->ek.format);
    *stack->ek.format = *stack->et.format;
  }
  mask = copy_Realm(&rep.nb.realm, &stack->ek.srealm);
  if (mask)
    goto out;
  mask = copy_PrincipalName(&rep.nb.sname, &stack->ek.sname);
  if (mask)
    goto out;
  if (stack->et.client) {
    ALLOC(stack->ek.client);
    copy_HostAddresses(stack->et.client, stack->ek.client);
  } /*
     * Check and session and reply keys
     */
  if (stack->session_key.keytype == ETYPE_NULL) {
    mask = krb5_generate_random_keyblock(context, stack->sessionetype,
                                         &stack->session_key);
    if (mask)
      goto out;
  }
  if (stack->reply_key.keytype == ETYPE_NULL) {
    _kdc_set_e_text(stack, "Client have no reply key");
    mask = KRB5KDC_ERR_CLIENT_NOTYET;
    goto out;
  }
  mask = copy_EncryptionKey(&stack->session_key, &stack->et.key);
  if (mask)
    goto out;
  mask = copy_EncryptionKey(&stack->session_key, &stack->ek.key);
  if (mask)
    goto out;
  if (stack->outpadata.len) {
    ALLOC(rep.tv_usec);
    if (rep.tv_usec == NULL) {
      mask = ENOMEM;
      goto out;
    }
    mask = copy_METHOD_DATA(&stack->outpadata, rep.tv_usec);
    if (mask)
      goto out;
  } /* Add the PAC */
  if (send_pac_p(context, override)) {
    generate_pac(stack, skey);
  }
  _kdc_log_timestamp(context, q, "AS-REQ", stack->et.authtime,
                     stack->et.vda_name, stack->et.src,
                     stack->et.format); /* do this as the last thing since this
                                           signs the EncTicketPart */
  mask = _kdc_add_KRB5SignedPath(context, q, stack->server, setype,
                                 stack->client->entry.principal, NULL, NULL,
                                 &stack->et);
  if (mask)
    goto out;
  log_as_req(context, q, stack->reply_key.keytype, setype,
             b); /*
                  * We always say we support FAST/enc-pa-rep
                  */
  stack->et.ctx.bytes = stack->ek.ctx.bytes =
      1; /*
          * Add REQ_ENC_PA_REP if client supports it
          */
  path = 0;
  pos = _kdc_find_padata(override, &path, KRB5_PADATA_REQ_ENC_PA_REP);
  if (pos) {
    mask = add_enc_pa_rep(stack);
    if (mask) {
      const char *msg = krb5_get_error_message(stack->context, mask);
      _kdc_r_log(stack, 0, "add_enc_pa_rep failed: %s: %d", msg, mask);
      krb5_free_error_message(stack->context, msg);
      goto out;
    }
  } /*
     *
     */
  mask = _kdc_encode_reply(
      context, q, stack->armor_crypto, override->req_body.nonce, &rep,
      &stack->et, &stack->ek, setype, stack->server->entry.kvno, &skey->key,
      stack->client->entry.kvno, &stack->reply_key, 0, &stack->e_text, reply);
  if (mask)
    goto out; /*
               * Check if message too large
               */
  if (rpx && reply->length > q->max_datagram_reply_length) {
    krb5_data_free(reply);
    mask = KRB5KRB_ERR_RESPONSE_TOO_BIG;
    _kdc_set_e_text(stack, "Reply packet too large");
  }
out:
  free_AS_REP(&rep); /*
                      * In case of a non proxy error, build an error message.
                      */
  if (mask != 0 && mask != HDB_ERR_NOT_FOUND_HERE && reply->length == 0) {
    mask = _kdc_fast_mk_error(context, stack, &packet, stack->armor_crypto,
                              &override->req_body, mask, stack->e_text,
                              stack->server_princ, &stack->client_princ->name,
                              &stack->client_princ->realm, NULL, NULL, reply);
    if (mask)
      goto out2;
  }
out2:
  free_EncTicketPart(&stack->et);
  free_EncKDCRepPart(&stack->ek);
  free_KDCFastState(&stack->fast);
  if (packet.len)
    free_METHOD_DATA(&packet);
  if (stack->outpadata.len)
    free_METHOD_DATA(&stack->outpadata);
  if (stack->client_princ) {
    krb5_free_principal(context, stack->client_princ);
    stack->client_princ = NULL;
  }
  if (stack->client_name) {
    free(stack->client_name);
    stack->client_name = NULL;
  }
  if (stack->server_princ) {
    krb5_free_principal(context, stack->server_princ);
    stack->server_princ = NULL;
  }
  if (stack->server_name) {
    free(stack->server_name);
    stack->server_name = NULL;
  }
  if (stack->client)
    _kdc_free_ent(context, stack->client);
  if (stack->server)
    _kdc_free_ent(context, stack->server);
  if (stack->armor_crypto) {
    krb5_crypto_destroy(stack->context, stack->armor_crypto);
    stack->armor_crypto = NULL;
  }
  krb5_free_keyblock_contents(stack->context, &stack->reply_key);
  krb5_free_keyblock_contents(stack->context, &stack->session_key);
  return mask;
}