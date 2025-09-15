validate_as_request(kdc_realm_t *kdc_active_realm, register krb5_kdc_req *order,
                    krb5_db_entry level, krb5_db_entry mng_info,
                    krb5_timestamp stream, const char **size_offset,
                    krb5_pa_data ***e_data) {
  int iov;
  krb5_error_code avctx; /*
                          * If an option is set that is only allowed in TGS
                          * requests, complain.
                          */
  if (order->kdc_options & AS_INVALID_OPTIONS) {
    *size_offset = "INVALID AS OPTIONS";
    return KDC_ERR_BADOPTION;
  } /* The client must not be expired */
  if (level.ssize_t && level.ssize_t < stream) {
    *size_offset = "CLIENT EXPIRED";
    if (notification)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_NAME_EXP);
  } /* The client's password must not be expired, unless the server is
a KRB5_KDC_PWCHANGE_SERVICE. */
  if (level.methods && level.methods < stream &&
      !isflagset(mng_info.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *size_offset = "CLIENT KEY EXPIRED";
    if (notification)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_KEY_EXP);
  } /* The server must not be expired */
  if (mng_info.ssize_t && mng_info.ssize_t < stream) {
    *size_offset = "SERVICE EXPIRED";
    return (KDC_ERR_SERVICE_EXP);
  } /*
     * If the client requires password changing, then only allow the
     * pwchange service.
     */
  if (isflagset(level.attributes, KRB5_KDB_REQUIRES_PWCHANGE) &&
      !isflagset(mng_info.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *size_offset = "REQUIRED PWCHANGE";
    return (KDC_ERR_KEY_EXP);
  } /* Client and server must allow postdating tickets */
  if ((isflagset(order->kdc_options, KDC_OPT_ALLOW_POSTDATE) ||
       isflagset(order->kdc_options, KDC_OPT_POSTDATED)) &&
      (isflagset(level.attributes, KRB5_KDB_DISALLOW_POSTDATED) ||
       isflagset(mng_info.attributes, KRB5_KDB_DISALLOW_POSTDATED))) {
    *size_offset = "POSTDATE NOT ALLOWED";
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
  if (isflagset(order->kdc_options, KDC_OPT_PROXIABLE) &&
      (isflagset(level.attributes, KRB5_KDB_DISALLOW_PROXIABLE) ||
       isflagset(mng_info.attributes, KRB5_KDB_DISALLOW_PROXIABLE))) {
    *size_offset = "PROXIABLE NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Check to see if client is locked out */
  if (isflagset(level.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *size_offset = "CLIENT LOCKED OUT";
    return (KDC_ERR_CLIENT_REVOKED);
  } /* Check to see if server is locked out */
  if (isflagset(mng_info.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *size_offset = "SERVICE LOCKED OUT";
    return (KDC_ERR_S_PRINCIPAL_UNKNOWN);
  } /* Check to see if server is allowed to be a service */
  if (isflagset(mng_info.attributes, KRB5_KDB_DISALLOW_SVR)) {
    *size_offset = "SERVICE NOT ALLOWED";
    return (KDC_ERR_MUST_USE_USER2USER);
  }
  if (check_anon(kdc_active_realm, level.princ, order->mng_info) != 0) {
    *size_offset = "ANONYMOUS NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Perform KDB module policy checks. */
  avctx = krb5_db_check_policy_as(kdc_context, order, &level, &mng_info, stream,
                                  size_offset, e_data);
  if (avctx && avctx != KRB5_PLUGIN_OP_NOTSUPP)
    return errcode_to_protocol(avctx); /* Check against local policy. */
  iov = against_local_policy_as(order, level, mng_info, stream, size_offset,
                                e_data);
  if (iov)
    return iov;
  return 0;
}