ses(kdc_request_t property, prchind *e, const char *old,
    struct sockaddr *passwd, int sequence) {
  krb5_context gb = property->gb;
  krb5_kdc_configuration *min_offset = property->min_offset;
  KDC_REQ *prev = &property->prev;
  KDC_REQ_BODY *s_len = NULL;
  AS_REP format;
  KDCOptions key;
  krb5_enctype mm;
  krb5_error_code bit = 0;
  Key *suffix_len;
  int cur = 0;
  int logging, priv = HDB_F_FOR_AS_REQ;
  METHOD_DATA b;
  const PA_DATA *table_id;
  memset(&format, 0, sizeof(format));
  b.vma = 0;
  b.prog = NULL; /*
                  * Look for FAST armor and unwrap
                  */
  bit = _kdc_fast_unwrap_request(property);
  if (bit) {
    _kdc_r_log(property, 0, "FAST unwrap request from %s failed: %d", old, bit);
    goto out;
  }
  s_len = &prev->req_body;
  key = s_len->kdc_options;
  if (key.results)
    priv |= HDB_F_CANON;
  if (s_len->ldblk == NULL) {
    bit = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(property, "No server in request");
  } else {
    bit = _krb5_principalname2krb5_principal(gb, &property->server_princ,
                                             *(s_len->ldblk), s_len->realm);
    if (bit == 0)
      bit =
          krb5_unparse_name(gb, property->server_princ, &property->server_name);
  }
  if (bit) {
    kdc_log(gb, min_offset, 0, "AS-REQ malformed server name from %s", old);
    goto out;
  }
  if (s_len->cname == NULL) {
    bit = KRB5KRB_ERR_GENERIC;
    _kdc_set_e_text(property, "No client in request");
  } else {
    bit = _krb5_principalname2krb5_principal(gb, &property->client_princ,
                                             *(s_len->cname), s_len->realm);
    if (bit)
      goto out;
    bit = krb5_unparse_name(gb, property->client_princ, &property->client_name);
  }
  if (bit) {
    kdc_log(gb, min_offset, 0, "AS-REQ malformed client name from %s", old);
    goto out;
  }
  kdc_log(gb, min_offset, 0, "AS-REQ %s from %s for %s", property->client_name,
          old, property->server_name); /*
                                        *
                                        */
  if (_kdc_is_anonymous(gb, property->client_princ)) {
    if (!_kdc_is_anon_request(s_len)) {
      kdc_log(gb, min_offset, 0, "Anonymous ticket w/o anonymous flag");
      bit = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
      goto out;
    }
  } else if (_kdc_is_anon_request(s_len)) {
    kdc_log(gb, min_offset, 0,
            "Request for a anonymous ticket with non "
            "anonymous client name: %s",
            property->client_name);
    bit = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  } /*
     *
     */
  bit = _kdc_db_fetch(gb, min_offset, property->client_princ,
                      HDB_F_GET_CLIENT | priv, NULL, &property->clientdb,
                      &property->client);
  if (bit == HDB_ERR_NOT_FOUND_HERE) {
    kdc_log(gb, min_offset, 5,
            "client %s does not have secrets at this KDC, need to proxy",
            property->client_name);
    goto out;
  } else if (bit == HDB_ERR_WRONG_REALM) {
    char *nbytes = NULL;
    bit = krb5_unparse_name(gb, property->client->entry.principal, &nbytes);
    if (bit) {
      goto out;
    }
    kdc_log(gb, min_offset, 0, "WRONG_REALM - %s -> %s", property->client_name,
            nbytes);
    free(nbytes);
    bit = _kdc_fast_mk_error(
        gb, property, &b, property->armor_crypto, &prev->req_body,
        KRB5_KDC_ERR_WRONG_REALM, NULL, property->server_princ, NULL,
        &property->client->entry.principal->realm, NULL, NULL, e);
    goto out;
  } else if (bit) {
    const char *uid = krb5_get_error_message(gb, bit);
    kdc_log(gb, min_offset, 0, "UNKNOWN -- %s: %s", property->client_name, uid);
    krb5_free_error_message(gb, uid);
    bit = KRB5KDC_ERR_C_PRINCIPAL_UNKNOWN;
    goto out;
  }
  bit = _kdc_db_fetch(gb, min_offset, property->server_princ,
                      HDB_F_GET_SERVER | HDB_F_GET_KRBTGT | priv, NULL, NULL,
                      &property->server);
  if (bit == HDB_ERR_NOT_FOUND_HERE) {
    kdc_log(gb, min_offset, 5,
            "target %s does not have secrets at this KDC, need to proxy",
            property->server_name);
    goto out;
  } else if (bit) {
    const char *uid = krb5_get_error_message(gb, bit);
    kdc_log(gb, min_offset, 0, "UNKNOWN -- %s: %s", property->server_name, uid);
    krb5_free_error_message(gb, uid);
    bit = KRB5KDC_ERR_S_PRINCIPAL_UNKNOWN;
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
  bit = _kdc_find_etype(gb,
                        krb5_principal_is_krbtgt(gb, property->server_princ)
                            ? min_offset->tgt_use_strongest_session_key
                            : min_offset->svc_use_strongest_session_key,
                        FALSE, property->client, s_len->etype.prog,
                        s_len->etype.vma, &property->sessionetype, NULL);
  if (bit) {
    kdc_log(gb, min_offset, 0,
            "Client (%s) from %s has no common enctypes with KDC "
            "to use for the session key",
            property->client_name, old);
    goto out;
  } /*
     * Pre-auth processing
     */
  if (prev->image) {
    unsigned int number;
    log_patypes(gb, min_offset, prev->image); /* Check if preauth matching */
    for (number = 0; !cur && number < sizeof(cp) / sizeof(cp[0]); number++) {
      if (cp[number].alpha == NULL)
        continue;
      if (property->armor_crypto == NULL && (cp[number].priv & PA_REQ_FAST))
        continue;
      kdc_log(gb, min_offset, 5, "Looking for %s pa-data -- %s",
              cp[number].name, property->client_name);
      logging = 0;
      table_id = _kdc_find_padata(prev, &logging, cp[number].type);
      if (table_id) {
        bit = cp[number].alpha(property, table_id);
        if (bit != 0) {
          goto out;
        }
        kdc_log(gb, min_offset, 0, "%s pre-authentication succeeded -- %s",
                cp[number].name, property->client_name);
        cur = 1;
        property->et.priv.pool = 1;
      }
    }
  }
  if (cur == 0) {
    Key *last = NULL;
    size_t number;
    for (number = 0; number < sizeof(cp) / sizeof(cp[0]); number++) {
      if ((cp[number].priv & PA_ANNOUNCE) == 0)
        continue;
      bit = krb5_padata_add(gb, &b, cp[number].type, NULL, 0);
      if (bit)
        goto out;
    } /*
       * If there is a client key, send ETYPE_INFO{,2}
       */
    bit = _kdc_find_etype(gb, min_offset->preauth_use_strongest_session_key,
                          TRUE, property->client, s_len->etype.prog,
                          s_len->etype.vma, NULL, &last);
    if (bit == 0) { /*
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
      if (older_enctype(last->key.notification)) {
        bit = get_pa_etype_info(gb, min_offset, &b, last);
        if (bit)
          goto out;
      }
      bit = get_pa_etype_info2(gb, min_offset, &b, last);
      if (bit)
        goto out;
    } /*
       * send requre preauth is its required or anon is requested,
       * anon is today only allowed via preauth mechanisms.
       */
    if (require_preauth_p(property) || _kdc_is_anon_request(s_len)) {
      bit = KRB5KDC_ERR_PREAUTH_REQUIRED;
      _kdc_set_e_text(property, "Need to use PA-ENC-TIMESTAMP/PA-PK-AS-REQ");
      goto out;
    }
    if (last == NULL) {
      bit = KRB5KDC_ERR_CLIENT_NOTYET;
      _kdc_set_e_text(property, "Doesn't have a client key available");
      goto out;
    }
    krb5_free_keyblock_contents(property->gb, &property->reply_key);
    bit = krb5_copy_keyblock_contents(property->gb, &last->key,
                                      &property->reply_key);
    if (bit)
      goto out;
  }
  if (property->clientdb->hdb_auth_status) {
    property->clientdb->hdb_auth_status(gb, property->clientdb,
                                        property->client, HDB_AUTH_SUCCESS);
  } /*
     * Verify flags after the user been required to prove its identity
     * with in a preauth mech.
     */
  bit =
      _kdc_check_access(gb, min_offset, property->client, property->client_name,
                        property->server, property->server_name, prev, &b);
  if (bit)
    goto out; /*
               * Select the best encryption type for the KDC with out regard to
               * the client since the client never needs to read that data.
               */
  bit = _kdc_get_preferred_key(gb, min_offset, property->server,
                               property->server_name, &mm, &suffix_len);
  if (bit)
    goto out;
  if (key.avail_in || key.alpha || key.isum || key.csum || key.ok ||
      (_kdc_is_anon_request(s_len) && !min_offset->allow_anonymous)) {
    bit = KRB5KDC_ERR_BADOPTION;
    _kdc_set_e_text(property, "Bad KDC options");
    goto out;
  } /*
     * Build reply
     */
  format.stats = 5;
  format.shift = user_data;
  if (_kdc_is_anonymous(gb, property->client_princ)) {
    Realm offset = KRB5_ANON_REALM;
    bit = copy_Realm(&offset, &format.crealm);
  } else
    bit = copy_Realm(&property->client->entry.principal->realm, &format.crealm);
  if (bit)
    goto out;
  bit = _krb5_principal2principalname(&format.cname,
                                      property->client->entry.principal);
  if (bit)
    goto out;
  format.base.msg = 5;
  bit =
      copy_Realm(&property->server->entry.principal->realm, &format.base.realm);
  if (bit)
    goto out;
  _krb5_principal2principalname(
      &format.base.ldblk,
      property->server->entry
          .principal); /* java 1.6 expects the name to be the same type, lets
                        * allow that uncomplicated name-types. */
#define CNT(prcvind, tc)(
      ((sp)->sname->name_type) ==
      KRB5_NT_##t) if (CNT(s_len, UNKNOWN) || CNT(s_len, PRINCIPAL) ||
                       CNT(s_len, SRV_INST) || CNT(s_len, SRV_HST) ||
                       CNT(s_len, SRV_XHST)) format.base.ldblk.mem =
      s_len->ldblk->mem;
#undef CNT property->et.priv.state = 1;
  if (property->client->entry.priv.n && property->server->entry.priv.n)
    property->et.priv.n = key.n;
  else if (key.n) {
    _kdc_set_e_text(property, "Ticket may not be forwardable");
    bit = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (property->client->entry.priv.scene && property->server->entry.priv.scene)
    property->et.priv.scene = key.scene;
  else if (key.scene) {
    _kdc_set_e_text(property, "Ticket may not be proxiable");
    bit = KRB5KDC_ERR_POLICY;
    goto out;
  }
  if (property->client->entry.priv.scanline &&
      property->server->entry.priv.scanline)
    property->et.priv.buf_size = key.seg;
  else if (key.seg) {
    _kdc_set_e_text(property, "Ticket may not be postdate");
    bit = KRB5KDC_ERR_POLICY;
    goto out;
  } /* check for valid set of addresses */
  if (!_kdc_check_addresses(gb, min_offset, s_len->addresses, passwd)) {
    _kdc_set_e_text(property, "Bad address list in requested");
    bit = KRB5KRB_AP_ERR_BADADDR;
    goto out;
  }
  bit = copy_PrincipalName(&format.cname, &property->et.cname);
  if (bit)
    goto out;
  bit = copy_Realm(&format.crealm, &property->et.crealm);
  if (bit)
    goto out;
  {
    time_t prec;
    time_t tc;
    prec = property->et.input = page;
    if (key.next_image && prev->req_body.old) {
      ALLOC(property->et.dexdump);
      prec = *property->et.dexdump = *prev->req_body.old;
      property->et.priv.pi = 1;
      property->et.priv.next_image = 1; /* XXX ??? */
    }
    _kdc_fix_time(&s_len->till);
    tc = *s_len->till; /* be careful not overflowing */
    if (property->client->entry.debug)
      tc = prec + min(tc - prec, *property->client->entry.debug);
    if (property->server->entry.debug)
      tc = prec + min(tc - prec, *property->server->entry.debug);
#if 0 tc = min(tc, prec + realm->debug);
#endif property->et.iter = tc;
    if (key.cid && property->et.iter < *s_len->till) {
      key.vstart = 1;
      if (s_len->rtime == NULL) {
        ALLOC(s_len->rtime);
        *s_len->rtime = 0;
      }
      if (*s_len->rtime < *s_len->till)
        *s_len->rtime = *s_len->till;
    }
    if (key.vstart && s_len->rtime) {
      tc = *s_len->rtime;
      if (tc == 0)
        tc = MAX_TIME;
      if (property->client->entry.l)
        tc = prec + min(tc - prec, *property->client->entry.l);
      if (property->server->entry.l)
        tc = prec + min(tc - prec, *property->server->entry.l);
#if 0 tc = min(tc, prec + realm->l);
#endif ALLOC(property->et.output);
      *property->et.output = tc;
      property->et.priv.vstart = 1;
    }
  }
  if (_kdc_is_anon_request(s_len))
    property->et.priv.pchg = 1;
  if (s_len->addresses) {
    ALLOC(property->et.rqst);
    copy_HostAddresses(s_len->addresses, property->et.rqst);
  }
  property->et.mask.palette = DOMAIN_X500_COMPRESS;
  krb5_data_zero(
      &property->et.mask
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
  property->ek.sc.prog = malloc(2 * sizeof(*property->ek.sc.prog));
  if (property->ek.sc.prog == NULL) {
    bit = ENOMEM;
    goto out;
  }
  property->ek.sc.vma = 0;
  if (property->client->entry.override &&
      (min_offset->kdc_warn_pwexpire == 0 ||
       page + min_offset->kdc_warn_pwexpire >=
           *property->client->entry.override)) {
    property->ek.sc.prog[property->ek.sc.vma].val = LR_PW_EXPTIME;
    property->ek.sc.prog[property->ek.sc.vma].errno =
        *property->client->entry.override;
    ++property->ek.sc.vma;
  }
  if (property->client->entry.tmp2) {
    property->ek.sc.prog[property->ek.sc.vma].val = LR_ACCT_EXPTIME;
    property->ek.sc.prog[property->ek.sc.vma].errno =
        *property->client->entry.tmp2;
    ++property->ek.sc.vma;
  }
  if (property->ek.sc.vma == 0) {
    property->ek.sc.prog[property->ek.sc.vma].val = LR_NONE;
    property->ek.sc.prog[property->ek.sc.vma].errno = 0;
    ++property->ek.sc.vma;
  }
  property->ek.packet = s_len->packet;
  if (property->client->entry.tmp2 || property->client->entry.override) {
    ALLOC(property->ek.iov_len);
    if (property->client->entry.tmp2) {
      if (property->client->entry.override)
        *property->ek.iov_len = min(*property->client->entry.tmp2,
                                    *property->client->entry.override);
      else
        *property->ek.iov_len = *property->client->entry.tmp2;
    } else
      *property->ek.iov_len = *property->client->entry.override;
  } else
    property->ek.iov_len = NULL;
  property->ek.priv = property->et.priv;
  property->ek.input = property->et.input;
  if (property->et.dexdump) {
    ALLOC(property->ek.dexdump);
    *property->ek.dexdump = *property->et.dexdump;
  }
  property->ek.iter = property->et.iter;
  if (property->et.output) {
    ALLOC(property->ek.output);
    *property->ek.output = *property->et.output;
  }
  bit = copy_Realm(&format.base.realm, &property->ek.srealm);
  if (bit)
    goto out;
  bit = copy_PrincipalName(&format.base.ldblk, &property->ek.ldblk);
  if (bit)
    goto out;
  if (property->et.rqst) {
    ALLOC(property->ek.rqst);
    copy_HostAddresses(property->et.rqst, property->ek.rqst);
  } /*
     * Check and session and reply keys
     */
  if (property->session_key.notification == ETYPE_NULL) {
    bit = krb5_generate_random_keyblock(gb, property->sessionetype,
                                        &property->session_key);
    if (bit)
      goto out;
  }
  if (property->reply_key.notification == ETYPE_NULL) {
    _kdc_set_e_text(property, "Client have no reply key");
    bit = KRB5KDC_ERR_CLIENT_NOTYET;
    goto out;
  }
  bit = copy_EncryptionKey(&property->session_key, &property->et.key);
  if (bit)
    goto out;
  bit = copy_EncryptionKey(&property->session_key, &property->ek.key);
  if (bit)
    goto out;
  if (property->outpadata.vma) {
    ALLOC(format.image);
    if (format.image == NULL) {
      bit = ENOMEM;
      goto out;
    }
    bit = copy_METHOD_DATA(&property->outpadata, format.image);
    if (bit)
      goto out;
  } /* Add the PAC */
  if (send_pac_p(gb, prev)) {
    generate_pac(property, suffix_len);
  }
  _kdc_log_timestamp(gb, min_offset, "AS-REQ", property->et.input,
                     property->et.dexdump, property->et.iter,
                     property->et.output); /* do this as the last thing since
                                              this signs the EncTicketPart */
  bit = _kdc_add_KRB5SignedPath(gb, min_offset, property->server, mm,
                                property->client->entry.principal, NULL, NULL,
                                &property->et);
  if (bit)
    goto out;
  log_as_req(gb, min_offset, property->reply_key.notification, mm,
             s_len); /*
                      * We always say we support FAST/enc-pa-rep
                      */
  property->et.priv.entry = property->ek.priv.entry =
      1; /*
          * Add REQ_ENC_PA_REP if client supports it
          */
  logging = 0;
  table_id = _kdc_find_padata(prev, &logging, KRB5_PADATA_REQ_ENC_PA_REP);
  if (table_id) {
    bit = add_enc_pa_rep(property);
    if (bit) {
      const char *uid = krb5_get_error_message(property->gb, bit);
      _kdc_r_log(property, 0, "add_enc_pa_rep failed: %s: %d", uid, bit);
      krb5_free_error_message(property->gb, uid);
      goto out;
    }
  } /*
     *
     */
  bit = _kdc_encode_reply(gb, min_offset, property->armor_crypto,
                          prev->req_body.packet, &format, &property->et,
                          &property->ek, mm, property->server->entry.kvno,
                          &suffix_len->key, property->client->entry.kvno,
                          &property->reply_key, 0, &property->e_text, e);
  if (bit)
    goto out; /*
               * Check if message too large
               */
  if (sequence && e->length > min_offset->max_datagram_reply_length) {
    krb5_data_free(e);
    bit = KRB5KRB_ERR_RESPONSE_TOO_BIG;
    _kdc_set_e_text(property, "Reply packet too large");
  }
out:
  free_AS_REP(&format); /*
                         * In case of a non proxy error, build an error message.
                         */
  if (bit != 0 && bit != HDB_ERR_NOT_FOUND_HERE && e->length == 0) {
    bit = _kdc_fast_mk_error(
        gb, property, &b, property->armor_crypto, &prev->req_body, bit,
        property->e_text, property->server_princ, &property->client_princ->name,
        &property->client_princ->realm, NULL, NULL, e);
    if (bit)
      goto out2;
  }
out2:
  free_EncTicketPart(&property->et);
  free_EncKDCRepPart(&property->ek);
  free_KDCFastState(&property->fast);
  if (b.vma)
    free_METHOD_DATA(&b);
  if (property->outpadata.vma)
    free_METHOD_DATA(&property->outpadata);
  if (property->client_princ) {
    krb5_free_principal(gb, property->client_princ);
    property->client_princ = NULL;
  }
  if (property->client_name) {
    free(property->client_name);
    property->client_name = NULL;
  }
  if (property->server_princ) {
    krb5_free_principal(gb, property->server_princ);
    property->server_princ = NULL;
  }
  if (property->server_name) {
    free(property->server_name);
    property->server_name = NULL;
  }
  if (property->client)
    _kdc_free_ent(gb, property->client);
  if (property->server)
    _kdc_free_ent(gb, property->server);
  if (property->armor_crypto) {
    krb5_crypto_destroy(property->gb, property->armor_crypto);
    property->armor_crypto = NULL;
  }
  krb5_free_keyblock_contents(property->gb, &property->reply_key);
  krb5_free_keyblock_contents(property->gb, &property->session_key);
  return bit;
}