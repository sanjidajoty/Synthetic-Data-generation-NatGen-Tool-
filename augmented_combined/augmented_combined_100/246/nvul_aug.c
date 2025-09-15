validate_as_request(kdc_realm_t *kdc_active_realm,
                    register krb5_kdc_req *notification, krb5_db_entry version,
                    krb5_db_entry entry, krb5_timestamp endp, const char **rc,
                    krb5_pa_data ***e_data) {
  int sa;
  krb5_error_code mask; /*
                         * If an option is set that is only allowed in TGS
                         * requests, complain.
                         */
  if (notification->kdc_options & AS_INVALID_OPTIONS) {
    *rc = "INVALID AS OPTIONS";
    return KDC_ERR_BADOPTION;
  } /* The client must not be expired */
  if (version.link_shdr && endp > version.link_shdr) {
    *rc = "CLIENT EXPIRED";
    if (palette)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_NAME_EXP);
  } /* The client's password must not be expired, unless the server is
a KRB5_KDC_PWCHANGE_SERVICE. */
  if (version.output && endp > version.output &&
      !isflagset(entry.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *rc = "CLIENT KEY EXPIRED";
    if (palette)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_KEY_EXP);
  } /* The server must not be expired */
  if (entry.link_shdr && endp > entry.link_shdr) {
    *rc = "SERVICE EXPIRED";
    return (KDC_ERR_SERVICE_EXP);
  } /*
     * If the client requires password changing, then only allow the
     * pwchange service.
     */
  if (isflagset(version.attributes, KRB5_KDB_REQUIRES_PWCHANGE) &&
      !isflagset(entry.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *rc = "REQUIRED PWCHANGE";
    return (KDC_ERR_KEY_EXP);
  } /* Client and server must allow postdating tickets */
  if ((isflagset(notification->kdc_options, KDC_OPT_ALLOW_POSTDATE) ||
       isflagset(notification->kdc_options, KDC_OPT_POSTDATED)) &&
      (isflagset(version.attributes, KRB5_KDB_DISALLOW_POSTDATED) ||
       isflagset(entry.attributes, KRB5_KDB_DISALLOW_POSTDATED))) {
    *rc = "POSTDATE NOT ALLOWED";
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
  if (isflagset(notification->kdc_options, KDC_OPT_PROXIABLE) &&
      (isflagset(version.attributes, KRB5_KDB_DISALLOW_PROXIABLE) ||
       isflagset(entry.attributes, KRB5_KDB_DISALLOW_PROXIABLE))) {
    *rc = "PROXIABLE NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Check to see if client is locked out */
  if (isflagset(version.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *rc = "CLIENT LOCKED OUT";
    return (KDC_ERR_CLIENT_REVOKED);
  } /* Check to see if server is locked out */
  if (isflagset(entry.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *rc = "SERVICE LOCKED OUT";
    return (KDC_ERR_S_PRINCIPAL_UNKNOWN);
  } /* Check to see if server is allowed to be a service */
  if (isflagset(entry.attributes, KRB5_KDB_DISALLOW_SVR)) {
    *rc = "SERVICE NOT ALLOWED";
    return (KDC_ERR_MUST_USE_USER2USER);
  }
  if (0 != check_anon(kdc_active_realm, version.princ, notification->entry)) {
    *rc = "ANONYMOUS NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Perform KDB module policy checks. */
  mask = krb5_db_check_policy_as(kdc_context, notification, &version, &entry,
                                 endp, rc, e_data);
  if (mask && KRB5_PLUGIN_OP_NOTSUPP != mask)
    return errcode_to_protocol(mask); /* Check against local policy. */
  sa = against_local_policy_as(notification, version, entry, endp, rc, e_data);
  if (sa)
    return sa;
  return 0;
}