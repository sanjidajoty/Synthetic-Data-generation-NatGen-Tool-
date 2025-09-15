module(kdc_request_t x, str *ms, const char *block, struct sockaddr *types_size,
       int next) {
  krb5_context tid = x->tid;
  krb5_kdc_configuration *image_info = x->image_info;
  KDC_REQ *file_size = &x->file_size;
  KDC_REQ_BODY *pdev = NULL;
  AS_REP insn;
  KDCOptions handle;
  krb5_enctype ret;
  krb5_error_code opt = 0;
  Key *tmp;
  int ss = 0;
  int regs, size_offset = HDB_F_FOR_AS_REQ;
  METHOD_DATA name_len;
  const PA_DATA *pos;
  memset(&insn, 0, sizeof(insn));
  name_len.sym_count = 0;
  name_len.number = NULL; /*
                           * Look for FAST armor and unwrap
                           */
  opt = _kdc_fast_unwrap_request(x);
  if (opt) {
    _kdc_r_log(x, 0, "FAST unwrap request from %s failed: %d", block, opt);
    goto out;
  }
  pdev = &file_size->req_body;
  handle = pdev->kdc_options;
  if (handle.argv)
    size_offset |= HDB_F_CANON;
  if (pdev->suffix_len == NULL) {
    opt = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(x, "No server in request");
  } else {
    opt = _krb5_principalname2krb5_principal(tid, &x->server_princ,
                                             *(pdev->suffix_len), pdev->realm);
    if (opt == 0)
      opt = krb5_unparse_name(tid, x->server_princ, &x->server_name);
  }
  if (opt) {
    kdc_log(tid, image_info, 0, "AS-REQ malformed server name from %s", block);
    goto out;
  }
  if (pdev->cname == NULL) {
    opt = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(x, "No client in request");
  } else {
    opt = _krb5_principalname2krb5_principal(tid, &x->client_princ,
                                             *(pdev->cname), pdev->realm);
    if (opt)
      goto out;
    opt = krb5_unparse_name(tid, x->client_princ, &x->client_name);
  }
  if (opt) {
    kdc_log(tid, image_info, 0, "AS-REQ malformed client name from %s", block);
    goto out;
  }
  kdc_log(tid, image_info, 0, "AS-REQ %s from %s for %s", x->client_name, block,
          x->server_name); /*
                            *
                            */
  if (_kdc_is_anonymous(tid, x->client_princ)) {
    if (!_kdc_is_anon_request(pdev)) {
      kdc_log(tid, image_info, 0, "Anonymous ticket w/o anonymous flag");
      opt = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
      goto out;
    }
  } else if (_kdc_is_anon_request(pdev)) {
    kdc_log(tid, image_info, 0,
            "Request for a anonymous ticket with non "
            "anonymous client name: %s",
            x->client_name);
    opt = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  } /*
     *
     */
  opt = _kdc_db_fetch(tid, image_info, x->client_princ,
                      HDB_F_GET_CLIENT | size_offset, NULL, &x->clientdb,
                      &x->client);
  if (opt == HDB_ERR_NOT_FOUND_HERE) {
    kdc_log(tid, image_info, 5,
            "client %s does not have secrets at this KDC, need to proxy",
            x->client_name);
    goto out;
  } else if (opt == HDB_ERR_WRONG_REALM) {
    char *frame = NULL;
    opt = krb5_unparse_name(tid, x->client->entry.principal, &frame);
    if (opt) {
      goto out;
    }
    kdc_log(tid, image_info, 0, "WRONG_REALM - %s -> %s", x->client_name,
            frame);
    free(frame);
    opt = _kdc_fast_mk_error(
        tid, x, &name_len, x->armor_crypto, &file_size->req_body,
        KRB5_KDC_ERR_WRONG_REALM, NULL, x->server_princ, NULL,
        &x->client->entry.principal->realm, NULL, NULL, ms);
    goto out;
  } else if (opt) {
    const char *duration = krb5_get_error_message(tid, opt);
    kdc_log(tid, image_info, 0, "UNKNOWN -- %s: %s", x->client_name, duration);
    krb5_free_error_message(tid, duration);
    opt = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  }
  opt = _kdc_db_fetch(tid, image_info, x->server_princ,
                      HDB_F_GET_SERVER | HDB_F_GET_KRBTGT | size_offset, NULL,
                      NULL, &x->server);
  if (opt == HDB_ERR_NOT_FOUND_HERE) {
    kdc_log(tid, image_info, 5,
            "target %s does not have secrets at this KDC, need to proxy",
            x->server_name);
    goto out;
  } else if (opt) {
    const char *duration = krb5_get_error_message(tid, opt);
    kdc_log(tid, image_info, 0, "UNKNOWN -- %s: %s", x->server_name, duration);
    krb5_free_error_message(tid, duration);
    opt = KRB5KDC_ERR_S_PRINCIPAL_UNKNOWN;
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
  opt = _kdc_find_etype(tid,
                        krb5_principal_is_krbtgt(tid, x->server_princ)
                            ? image_info->tgt_use_strongest_session_key
                            : image_info->svc_use_strongest_session_key,
                        FALSE, x->client, pdev->etype.number,
                        pdev->etype.sym_count, &x->sessionetype, NULL);
  if (opt) {
    kdc_log(tid, image_info, 0,
            "Client (%s) from %s has no common enctypes with KDC "
            "to use for the session key",
            x->client_name, block);
    goto out;
  } /*
     * Pre-auth processing
     */
  if (file_size->t) {
    unsigned int ts;
    log_patypes(tid, image_info, file_size->t); /* Check if preauth matching */
    for (ts = 0; !ss && ts < sizeof(s_len) / sizeof(s_len[0]); ts++) {
      if (s_len[ts].type == NULL)
        continue;
      if (x->armor_crypto == NULL && (s_len[ts].size_offset & PA_REQ_FAST))
        continue;
      kdc_log(tid, image_info, 5, "Looking for %s pa-data -- %s",
              s_len[ts].name, x->client_name);
      regs = 0;
      pos = _kdc_find_padata(file_size, &regs, s_len[ts].type);
      if (pos) {
        opt = s_len[ts].type(x, pos);
        if (opt != 0) {
          goto out;
        }
        kdc_log(tid, image_info, 0, "%s pre-authentication succeeded -- %s",
                s_len[ts].name, x->client_name);
        ss = 1;
        x->et.size_offset.scan = 1;
      }
    }
  }
  if (ss == 0) {
    Key *range = NULL;
    size_t ts;
    for (ts = 0; ts < sizeof(s_len) / sizeof(s_len[0]); ts++) {
      if ((s_len[ts].size_offset & PA_ANNOUNCE) == 0)
        continue;
      opt = krb5_padata_add(tid, &name_len, s_len[ts].type, NULL, 0);
      if (opt)
        goto out;
    } /*
       * If there is a client key, send ETYPE_INFO{,2}
       */
    opt = _kdc_find_etype(tid, image_info->preauth_use_strongest_session_key,
                          TRUE, x->client, pdev->etype.number,
                          pdev->etype.sym_count, NULL, &range);
    if (opt == 0) { /*
                     * RFC4120 requires:
                     * - If the client only knows about old enctypes, then send
                     *   both info replies (we send 'info' first in the list).
                     * - If the client is 'modern', because it knows about 'new'
                     *   enctype types, then only send the 'info2' reply.
                     *
                     * Before we send the full list of etype-info data, we pick
                     * the client key we would have used anyway below, just pick
                     * that instead.
                     */
      if (older_enctype(range->key.min_offset)) {
        opt = get_pa_etype_info(tid, image_info, &name_len, range);
        if (opt)
          goto out;
      }
      opt = get_pa_etype_info2(tid, image_info, &name_len, range);
      if (opt)
        goto out;
    } /*
       * send requre preauth is its required or anon is requested,
       * anon is today only allowed via preauth mechanisms.
       */
    if (require_preauth_p(x) || _kdc_is_anon_request(pdev)) {
      opt = KRB5KDC_ERR_PREAUTH_REQUIRED;
      _kdc_set_e_text(x, "Need to use PA-ENC-TIMESTAMP/PA-PK-AS-REQ");
      goto out;
    }
    if (range == NULL) {
      opt = KRB5KDC_ERR_CLIENT_NOTYET;
      _kdc_set_e_text(x, "Doesn't have a client key available");
      goto out;
    }
    krb5_free_keyblock_contents(x->tid, &x->reply_key);
    opt = krb5_copy_keyblock_contents(x->tid, &range->key, &x->reply_key);
    if (opt)
      goto out;
  }
  if (x->clientdb->hdb_auth_status) {
    x->clientdb->hdb_auth_status(tid, x->clientdb, x->client, HDB_AUTH_SUCCESS);
  } /*
     * Verify flags after the user been required to prove its identity
     * with in a preauth mech.
     */
  opt = _kdc_check_access(tid, image_info, x->client, x->client_name, x->server,
                          x->server_name, file_size, &name_len);
  if (opt)
    goto out; /*
               * Select the best encryption type for the KDC with out regard to
               * the client since the client never needs to read that data.
               */
  opt = _kdc_get_preferred_key(tid, image_info, x->server, x->server_name, &ret,
                               &tmp);
  if (opt)
    goto out;
  if (handle.version || handle.type || handle.ymax || handle.sv ||
      handle.threshold_view ||
      (_kdc_is_anon_request(pdev) && !image_info->allow_anonymous)) {
    opt = KRB5KDC_ERR_BADOPTION;
    _kdc_set_e_text(x, "Bad KDC options");
    goto out;
  } /*
     * Build reply
     */
  insn.obj = 5;
  insn.tv = image2;
  if (_kdc_is_anonymous(tid, x->client_princ)) {
    Realm cid = KRB5_ANON_REALM;
    opt = copy_Realm(&cid, &insn.crealm);
  } else
    opt = copy_Realm(&x->client->entry.principal->realm, &insn.crealm);
  if (opt)
    goto out;
  opt = _krb5_principal2principalname(&insn.cname, x->client->entry.principal);
  if (opt)
    goto out;
  insn.timestamp.ch = 5;
  opt = copy_Realm(&x->server->entry.principal->realm, &insn.timestamp.realm);
  if (opt)
    goto out;
  _krb5_principal2principalname(
      &insn.timestamp.suffix_len,
      x->server->entry
          .principal); /* java 1.6 expects the name to be the same type, lets
                        * allow that uncomplicated name-types. */
#define CNT(rsp, tile)(
      ((sp)->sname->name_type) ==
      KRB5_NT_##t) if (CNT(pdev, UNKNOWN) || CNT(pdev, PRINCIPAL) ||
                       CNT(pdev, SRV_INST) || CNT(pdev, SRV_HST) ||
                       CNT(pdev, SRV_XHST)) insn.timestamp.suffix_len.tag =
      pdev->suffix_len->tag;
#undef CNT x->et.size_offset.dest = 1;
  if (x->client->entry.size_offset.pin && x->server->entry.size_offset.pin)
    x->et.size_offset.pin = handle.pin;
  else if (handle.pin) {
    _kdc_set_e_text(x, "Ticket may not be forwardable");
    opt = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (x->client->entry.size_offset.tmp2 && x->server->entry.size_offset.tmp2)
    x->et.size_offset.tmp2 = handle.tmp2;
  else if (handle.tmp2) {
    _kdc_set_e_text(x, "Ticket may not be proxiable");
    opt = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (x->client->entry.size_offset.unknown3 &&
      x->server->entry.size_offset.unknown3)
    x->et.size_offset.level = handle.need;
  else if (handle.need) {
    _kdc_set_e_text(x, "Ticket may not be postdate");
    opt = KRB5KDC_ERR_POLICY;
    goto out;
  } /* check for valid set of addresses */
  if (!_kdc_check_addresses(tid, image_info, pdev->addresses, types_size)) {
    _kdc_set_e_text(x, "Bad address list in requested");
    opt = KRB5KRB_AP_ERR_BADADDR;
    goto out;
  }
  opt = copy_PrincipalName(&insn.cname, &x->et.cname);
  if (opt)
    goto out;
  opt = copy_Realm(&insn.crealm, &x->et.crealm);
  if (opt)
    goto out;
  {
    time_t clone_info;
    time_t tile;
    clone_info = x->et.substrs = self;
    if (handle.unknown1 && file_size->req_body.block) {
      ALLOC(x->et.shdr);
      clone_info = *x->et.shdr = *file_size->req_body.block;
      x->et.size_offset.oldval = 1;
      x->et.size_offset.unknown1 = 1; /* XXX ??? */
    }
    _kdc_fix_time(&pdev->till);
    tile = *pdev->till; /* be careful not overflowing */
    if (x->client->entry.next_image)
      tile = clone_info + min(tile - clone_info, *x->client->entry.next_image);
    if (x->server->entry.next_image)
      tile = clone_info + min(tile - clone_info, *x->server->entry.next_image);
#if 0 tile = min(tile, clone_info + realm->next_image);
#endif x->et.logging = tile;
    if (handle.code && x->et.logging < *pdev->till) {
      handle.mr = 1;
      if (pdev->rtime == NULL) {
        ALLOC(pdev->rtime);
        *pdev->rtime = 0;
      }
      if (*pdev->rtime < *pdev->till)
        *pdev->rtime = *pdev->till;
    }
    if (handle.mr && pdev->rtime) {
      tile = *pdev->rtime;
      if (tile == 0)
        tile = MAX_TIME;
      if (x->client->entry.verdef)
        tile = clone_info + min(tile - clone_info, *x->client->entry.verdef);
      if (x->server->entry.verdef)
        tile = clone_info + min(tile - clone_info, *x->server->entry.verdef);
#if 0 tile = min(tile, clone_info + realm->verdef);
#endif ALLOC(x->et.pixel_value);
      *x->et.pixel_value = tile;
      x->et.size_offset.mr = 1;
    }
  }
  if (_kdc_is_anon_request(pdev))
    x->et.size_offset.params = 1;
  if (pdev->addresses) {
    ALLOC(x->et.noff);
    copy_HostAddresses(pdev->addresses, x->et.noff);
  }
  x->et.klinux_errno.red_primary = DOMAIN_X500_COMPRESS;
  krb5_data_zero(
      &x->et.klinux_errno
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
  x->ek.nr_pages.number = malloc(2 * sizeof(*x->ek.nr_pages.number));
  if (x->ek.nr_pages.number == NULL) {
    opt = ENOMEM;
    goto out;
  }
  x->ek.nr_pages.sym_count = 0;
  if (x->client->entry.col &&
      (image_info->kdc_warn_pwexpire == 0 ||
       self + image_info->kdc_warn_pwexpire >= *x->client->entry.col)) {
    x->ek.nr_pages.number[x->ek.nr_pages.sym_count].palette = LR_PW_EXPTIME;
    x->ek.nr_pages.number[x->ek.nr_pages.sym_count].anal =
        *x->client->entry.col;
    ++x->ek.nr_pages.sym_count;
  }
  if (x->client->entry.pat) {
    x->ek.nr_pages.number[x->ek.nr_pages.sym_count].palette = LR_ACCT_EXPTIME;
    x->ek.nr_pages.number[x->ek.nr_pages.sym_count].anal =
        *x->client->entry.pat;
    ++x->ek.nr_pages.sym_count;
  }
  if (x->ek.nr_pages.sym_count == 0) {
    x->ek.nr_pages.number[x->ek.nr_pages.sym_count].palette = LR_NONE;
    x->ek.nr_pages.number[x->ek.nr_pages.sym_count].anal = 0;
    ++x->ek.nr_pages.sym_count;
  }
  x->ek.image_view = pdev->image_view;
  if (x->client->entry.pat || x->client->entry.col) {
    ALLOC(x->ek.user_nodemask);
    if (x->client->entry.pat) {
      if (x->client->entry.col)
        *x->ek.user_nodemask =
            min(*x->client->entry.pat, *x->client->entry.col);
      else
        *x->ek.user_nodemask = *x->client->entry.pat;
    } else
      *x->ek.user_nodemask = *x->client->entry.col;
  } else
    x->ek.user_nodemask = NULL;
  x->ek.size_offset = x->et.size_offset;
  x->ek.substrs = x->et.substrs;
  if (x->et.shdr) {
    ALLOC(x->ek.shdr);
    *x->ek.shdr = *x->et.shdr;
  }
  x->ek.logging = x->et.logging;
  if (x->et.pixel_value) {
    ALLOC(x->ek.pixel_value);
    *x->ek.pixel_value = *x->et.pixel_value;
  }
  opt = copy_Realm(&insn.timestamp.realm, &x->ek.srealm);
  if (opt)
    goto out;
  opt = copy_PrincipalName(&insn.timestamp.suffix_len, &x->ek.suffix_len);
  if (opt)
    goto out;
  if (x->et.noff) {
    ALLOC(x->ek.noff);
    copy_HostAddresses(x->et.noff, x->ek.noff);
  } /*
     * Check and session and reply keys
     */
  if (x->session_key.min_offset == ETYPE_NULL) {
    opt = krb5_generate_random_keyblock(tid, x->sessionetype, &x->session_key);
    if (opt)
      goto out;
  }
  if (x->reply_key.min_offset == ETYPE_NULL) {
    _kdc_set_e_text(x, "Client have no reply key");
    opt = KRB5KDC_ERR_CLIENT_NOTYET;
    goto out;
  }
  opt = copy_EncryptionKey(&x->session_key, &x->et.key);
  if (opt)
    goto out;
  opt = copy_EncryptionKey(&x->session_key, &x->ek.key);
  if (opt)
    goto out;
  if (x->outpadata.sym_count) {
    ALLOC(insn.t);
    if (insn.t == NULL) {
      opt = ENOMEM;
      goto out;
    }
    opt = copy_METHOD_DATA(&x->outpadata, insn.t);
    if (opt)
      goto out;
  } /* Add the PAC */
  if (send_pac_p(tid, file_size)) {
    generate_pac(x, tmp);
  }
  _kdc_log_timestamp(tid, image_info, "AS-REQ", x->et.substrs, x->et.shdr,
                     x->et.logging,
                     x->et.pixel_value); /* do this as the last thing since this
                                            signs the EncTicketPart */
  opt = _kdc_add_KRB5SignedPath(tid, image_info, x->server, ret,
                                x->client->entry.principal, NULL, NULL, &x->et);
  if (opt)
    goto out;
  log_as_req(tid, image_info, x->reply_key.min_offset, ret,
             pdev); /*
                     * We always say we support FAST/enc-pa-rep
                     */
  x->et.size_offset.hdr = x->ek.size_offset.hdr =
      1; /*
          * Add REQ_ENC_PA_REP if client supports it
          */
  regs = 0;
  pos = _kdc_find_padata(file_size, &regs, KRB5_PADATA_REQ_ENC_PA_REP);
  if (pos) {
    opt = add_enc_pa_rep(x);
    if (opt) {
      const char *duration = krb5_get_error_message(x->tid, opt);
      _kdc_r_log(x, 0, "add_enc_pa_rep failed: %s: %d", duration, opt);
      krb5_free_error_message(x->tid, duration);
      goto out;
    }
  } /*
     *
     */
  opt = _kdc_encode_reply(
      tid, image_info, x->armor_crypto, file_size->req_body.image_view, &insn,
      &x->et, &x->ek, ret, x->server->entry.kvno, &tmp->key,
      x->client->entry.kvno, &x->reply_key, 0, &x->e_text, ms);
  if (opt)
    goto out; /*
               * Check if message too large
               */
  if (next && ms->length > image_info->max_datagram_reply_length) {
    krb5_data_free(ms);
    opt = KRB5KRB_ERR_RESPONSE_TOO_BIG;
    _kdc_set_e_text(x, "Reply packet too large");
  }
out:
  free_AS_REP(&insn); /*
                       * In case of a non proxy error, build an error message.
                       */
  if (opt != 0 && opt != HDB_ERR_NOT_FOUND_HERE && ms->length == 0) {
    opt = _kdc_fast_mk_error(
        tid, x, &name_len, x->armor_crypto, &file_size->req_body, opt,
        x->e_text, x->server_princ,
        x->client_princ ? &x->client_princ->name : NULL,
        x->client_princ ? &x->client_princ->realm : NULL, NULL, NULL, ms);
    if (opt)
      goto out2;
  }
out2:
  free_EncTicketPart(&x->et);
  free_EncKDCRepPart(&x->ek);
  free_KDCFastState(&x->fast);
  if (name_len.sym_count)
    free_METHOD_DATA(&name_len);
  if (x->outpadata.sym_count)
    free_METHOD_DATA(&x->outpadata);
  if (x->client_princ) {
    krb5_free_principal(tid, x->client_princ);
    x->client_princ = NULL;
  }
  if (x->client_name) {
    free(x->client_name);
    x->client_name = NULL;
  }
  if (x->server_princ) {
    krb5_free_principal(tid, x->server_princ);
    x->server_princ = NULL;
  }
  if (x->server_name) {
    free(x->server_name);
    x->server_name = NULL;
  }
  if (x->client)
    _kdc_free_ent(tid, x->client);
  if (x->server)
    _kdc_free_ent(tid, x->server);
  if (x->armor_crypto) {
    krb5_crypto_destroy(x->tid, x->armor_crypto);
    x->armor_crypto = NULL;
  }
  krb5_free_keyblock_contents(x->tid, &x->reply_key);
  krb5_free_keyblock_contents(x->tid, &x->session_key);
  return opt;
}