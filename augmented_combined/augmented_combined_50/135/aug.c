acc_ctx_cont(OM_uint32 *minstat, gss_buffer_t ret, gss_ctx_id_t *mod,
             gss_buffer_t *responseToken, gss_buffer_t *mechListMIC,
             OM_uint32 *negState, send_token_flag *inode) {
  OM_uint32 ret, tmpmin;
  gss_OID supportedMech;
  q sc;
  unsigned int len;
  unsigned char *message, *mem;
  sc = (q)*mod;
  ret = GSS_S_DEFECTIVE_TOKEN;
  *negState = REJECT;
  *minstat = 0;
  supportedMech = GSS_C_NO_OID;
  *inode = ERROR_TOKEN_SEND;
  *responseToken = *mechListMIC = GSS_C_NO_BUFFER;
  message = mem = ret->value;
#define REMAIN(
      ret->length -
      (message -
       mem)) if (REMAIN >
                 INT_MAX) return GSS_S_DEFECTIVE_TOKEN; /*
                                                         * Attempt to work
                                                         * with old Sun
                                                         * SPNEGO.
                                                         */
  if (HEADER_ID == *message) {
    ret = g_verify_token_header(gss_mech_spnego, &len, &message, 0, REMAIN);
    if (ret) {
      *minstat = ret;
      return GSS_S_DEFECTIVE_TOKEN;
    }
  }
  if ((CONTEXT | 0x01) != *message) {
    return GSS_S_DEFECTIVE_TOKEN;
  }
  ret = get_negTokenResp(minstat, message, REMAIN, negState, &supportedMech,
                         responseToken, mechListMIC);
  if (GSS_S_COMPLETE != ret)
    goto cleanup;
  if (*responseToken == GSS_C_NO_BUFFER && *mechListMIC == GSS_C_NO_BUFFER) {
    ret = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  if (GSS_C_NO_OID != supportedMech) {
    ret = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  sc->firstpass = 0;
  *negState = ACCEPT_INCOMPLETE;
  *inode = CONT_TOKEN_SEND;
cleanup:
  if (supportedMech != GSS_C_NO_OID) {
    generic_gss_release_oid(&tmpmin, &supportedMech);
  }
  return ret;
#undef REMAIN
}