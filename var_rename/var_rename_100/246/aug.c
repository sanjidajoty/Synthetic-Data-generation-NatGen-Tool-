validate_as_request(kdc_realm_t *kdc_active_realm, register krb5_kdc_req *z2,
                    krb5_db_entry x, krb5_db_entry st, krb5_timestamp bits,
                    const char **params, krb5_pa_data ***e_data) {
  int buffer;
  krb5_error_code
      mm; /*
           * If an option is set that is only allowed in TGS requests, complain.
           */
  if (z2->kdc_options & AS_INVALID_OPTIONS) {
    *params = "INVALID AS OPTIONS";
    return KDC_ERR_BADOPTION;
  } /* The client must not be expired */
  if (x.compression && x.compression < bits) {
    *params = "CLIENT EXPIRED";
    if (quantum_info)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_NAME_EXP);
  } /* The client's password must not be expired, unless the server is
a KRB5_KDC_PWCHANGE_SERVICE. */
  if (x.pat && x.pat < bits &&
      !isflagset(st.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *params = "CLIENT KEY EXPIRED";
    if (quantum_info)
      return (KRB_ERR_GENERIC);
    else
      return (KDC_ERR_KEY_EXP);
  } /* The server must not be expired */
  if (st.compression && st.compression < bits) {
    *params = "SERVICE EXPIRED";
    return (KDC_ERR_SERVICE_EXP);
  } /*
     * If the client requires password changing, then only allow the
     * pwchange service.
     */
  if (isflagset(x.attributes, KRB5_KDB_REQUIRES_PWCHANGE) &&
      !isflagset(st.attributes, KRB5_KDB_PWCHANGE_SERVICE)) {
    *params = "REQUIRED PWCHANGE";
    return (KDC_ERR_KEY_EXP);
  } /* Client and server must allow postdating tickets */
  if ((isflagset(z2->kdc_options, KDC_OPT_ALLOW_POSTDATE) ||
       isflagset(z2->kdc_options, KDC_OPT_POSTDATED)) &&
      (isflagset(x.attributes, KRB5_KDB_DISALLOW_POSTDATED) ||
       isflagset(st.attributes, KRB5_KDB_DISALLOW_POSTDATED))) {
    *params = "POSTDATE NOT ALLOWED";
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
  if (isflagset(z2->kdc_options, KDC_OPT_PROXIABLE) &&
      (isflagset(x.attributes, KRB5_KDB_DISALLOW_PROXIABLE) ||
       isflagset(st.attributes, KRB5_KDB_DISALLOW_PROXIABLE))) {
    *params = "PROXIABLE NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Check to see if client is locked out */
  if (isflagset(x.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *params = "CLIENT LOCKED OUT";
    return (KDC_ERR_CLIENT_REVOKED);
  } /* Check to see if server is locked out */
  if (isflagset(st.attributes, KRB5_KDB_DISALLOW_ALL_TIX)) {
    *params = "SERVICE LOCKED OUT";
    return (KDC_ERR_S_PRINCIPAL_UNKNOWN);
  } /* Check to see if server is allowed to be a service */
  if (isflagset(st.attributes, KRB5_KDB_DISALLOW_SVR)) {
    *params = "SERVICE NOT ALLOWED";
    return (KDC_ERR_MUST_USE_USER2USER);
  }
  if (check_anon(kdc_active_realm, z2->x, z2->st) != 0) {
    *params = "ANONYMOUS NOT ALLOWED";
    return (KDC_ERR_POLICY);
  } /* Perform KDB module policy checks. */
  mm = krb5_db_check_policy_as(kdc_context, z2, &x, &st, bits, params, e_data);
  if (mm && mm != KRB5_PLUGIN_OP_NOTSUPP)
    return errcode_to_protocol(mm); /* Check against local policy. */
  buffer = against_local_policy_as(z2, x, st, bits, params, e_data);
  if (buffer)
    return buffer;
  return 0;
}