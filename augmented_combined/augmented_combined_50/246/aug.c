validate_as_request(kdc_realm_t *kdc_active_realm, register krb5_kdc_req *af,
                    krb5_db_entry nb_sections, krb5_db_entry server,
                    krb5_timestamp kdc_time, const char **sock,
                    krb5_pa_data ***e_data) {
  int ctx;
  krb5_error_code ret; /*
                        * If an option is set that is only allowed in TGS
                        * requests, complain.
                        */
  if (af->kdc_options & AS_INVALID_OPTIONS) {
    *sock = "INVALID AS OPTIONS";
    return KDC_ERR_BADOPTION;
  } /* The client must not be expired */
  if (nb_sections.expiration && kdc_time > nb_sections.expiration) {
    *sock = "CLIENT EXPIRED";
    if (resp)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_NAME_EXP);
  } /* The client's password must not be expired, unless the server is
a KRB5_KDC_PWCHANGE_SERVICE. */
  if (nb_sections.pw_expiration && nb_sections.pw_expiration < kdc_time &&
      !isflagset(server.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *sock = "CLIENT KEY EXPIRED";
    if (resp)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_KEY_EXP);
  } /* The server must not be expired */
  if (server.expiration && kdc_time > server.expiration) {
    *sock = "SERVICE EXPIRED";
    return (KDC_ERR_SERVICE_EXP);
  } /*
     * If the client requires password changing, then only allow the
     * pwchange service.
     */
  if (isflagset(nb_sections.attributes, KRB5_KDB_REQUIRES_PWCHANGE) &&
      !isflagset(server.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *sock = "REQUIRED PWCHANGE";
    return (KDC_ERR_KEY_EXP);
  } /* Client and server must allow postdating tickets */
  if ((isflagset(af->kdc_options, KDC_OPT_ALLOW_POSTDATE) ||
       isflagset(af->kdc_options, KDC_OPT_POSTDATED)) &&
      (isflagset(nb_sections.attributes, KRB5_KDB_DISALLOW_POSTDATED) ||
       isflagset(server.attributes, KRB5_KDB_DISALLOW_POSTDATED))) {
    *sock = "POSTDATE NOT ALLOWED";
    return (KDC_ERR_CANNOT_POSTDATE);
  } /*
     * A Windows KDC will return KDC_ERR_PREAUTH_REQUIRED instead of
     * KDC_ERR_POLICY in the following case:
     *
     *   - KDC_OPT_FORWARDABLE is set in KDCOptions but local
     *     policy has KRB5_KDB_DISALLOW_FORWARDABLE set for the
     *     client, and;
     *   - KRB5_KDB_REQUIRES_PRE_AUTH is set for the client but
     *     preauthentication data is absent in the request.
     *
     * Hence, this check most be done after the check for preauth
     * data, and is now performed by validate_forwardable() (the
     * contents of which were previously below).
     */ /* Client and server must allow proxiable tickets */
  if (isflagset(af->kdc_options, KDC_OPT_PROXIABLE) &&
      (isflagset(nb_sections.attributes, KRB5_KDB_DISALLOW_PROXIABLE) ||
       isflagset(server.attributes, KRB5_KDB_DISALLOW_PROXIABLE))) {
    *sock = "PROXIABLE NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Check to see if client is locked out */
  if (isflagset(nb_sections.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *sock = "CLIENT LOCKED OUT";
    return (KDC_ERR_CLIENT_REVOKED);
  } /* Check to see if server is locked out */
  if (isflagset(server.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *sock = "SERVICE LOCKED OUT";
    return (KDC_ERR_S_PRINCIPAL_UNKNOWN);
  } /* Check to see if server is allowed to be a service */
  if (isflagset(server.attributes, KRB5_KDB_DISALLOW_SVR)) {
    *sock = "SERVICE NOT ALLOWED";
    return (KDC_ERR_MUST_USE_USER2USER);
  }
  if (0 != check_anon(kdc_active_realm, af->nb_sections, af->server)) {
    *sock = "ANONYMOUS NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Perform KDB module policy checks. */
  ret = krb5_db_check_policy_as(kdc_context, af, &nb_sections, &server,
                                kdc_time, sock, e_data);
  if (ret && ret != KRB5_PLUGIN_OP_NOTSUPP)
    return errcode_to_protocol(ret); /* Check against local policy. */
  ctx =
      against_local_policy_as(af, nb_sections, server, kdc_time, sock, e_data);
  if (ctx)
    return ctx;
  return 0;
}