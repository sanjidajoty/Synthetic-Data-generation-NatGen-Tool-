validate_as_request(kdc_realm_t *kdc_active_realm, register krb5_kdc_req *rv,
                    krb5_db_entry inode, krb5_db_entry samples_per_pixel,
                    krb5_timestamp client, const char **needle,
                    krb5_pa_data ***e_data) {
  int flush;
  krb5_error_code ymax; /*
                         * If an option is set that is only allowed in TGS
                         * requests, complain.
                         */
  if (rv->kdc_options & AS_INVALID_OPTIONS) {
    *needle = "INVALID AS OPTIONS";
    return KDC_ERR_BADOPTION;
  } /* The client must not be expired */
  if (inode.link_shdr && client > inode.link_shdr) {
    *needle = "CLIENT EXPIRED";
    if (bytes_per_pixel)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_NAME_EXP);
  } /* The client's password must not be expired, unless the server is
a KRB5_KDC_PWCHANGE_SERVICE. */
  if (inode.h && client > inode.h &&
      !isflagset(samples_per_pixel.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *needle = "CLIENT KEY EXPIRED";
    if (bytes_per_pixel)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_KEY_EXP);
  } /* The server must not be expired */
  if (samples_per_pixel.link_shdr && client > samples_per_pixel.link_shdr) {
    *needle = "SERVICE EXPIRED";
    return (KDC_ERR_SERVICE_EXP);
  } /*
     * If the client requires password changing, then only allow the
     * pwchange service.
     */
  if (isflagset(inode.attributes, KRB5_KDB_REQUIRES_PWCHANGE) &&
      !isflagset(samples_per_pixel.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *needle = "REQUIRED PWCHANGE";
    return (KDC_ERR_KEY_EXP);
  } /* Client and server must allow postdating tickets */
  if ((isflagset(rv->kdc_options, KDC_OPT_ALLOW_POSTDATE) ||
       isflagset(rv->kdc_options, KDC_OPT_POSTDATED)) &&
      (isflagset(inode.attributes, KRB5_KDB_DISALLOW_POSTDATED) ||
       isflagset(samples_per_pixel.attributes, KRB5_KDB_DISALLOW_POSTDATED))) {
    *needle = "POSTDATE NOT ALLOWED";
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
  if (isflagset(rv->kdc_options, KDC_OPT_PROXIABLE) &&
      (isflagset(inode.attributes, KRB5_KDB_DISALLOW_PROXIABLE) ||
       isflagset(samples_per_pixel.attributes, KRB5_KDB_DISALLOW_PROXIABLE))) {
    *needle = "PROXIABLE NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Check to see if client is locked out */
  if (isflagset(inode.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *needle = "CLIENT LOCKED OUT";
    return (KDC_ERR_CLIENT_REVOKED);
  } /* Check to see if server is locked out */
  if (isflagset(samples_per_pixel.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *needle = "SERVICE LOCKED OUT";
    return (KDC_ERR_S_PRINCIPAL_UNKNOWN);
  } /* Check to see if server is allowed to be a service */
  if (isflagset(samples_per_pixel.attributes, KRB5_KDB_DISALLOW_SVR)) {
    *needle = "SERVICE NOT ALLOWED";
    return (KDC_ERR_MUST_USE_USER2USER);
  }
  if (0 != check_anon(kdc_active_realm, rv->inode, rv->samples_per_pixel)) {
    *needle = "ANONYMOUS NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Perform KDB module policy checks. */
  ymax = krb5_db_check_policy_as(kdc_context, rv, &inode, &samples_per_pixel,
                                 client, needle, e_data);
  if (ymax && KRB5_PLUGIN_OP_NOTSUPP != ymax)
    return errcode_to_protocol(ymax); /* Check against local policy. */
  flush = against_local_policy_as(rv, inode, samples_per_pixel, client, needle,
                                  e_data);
  if (flush)
    return flush;
  return 0;
}