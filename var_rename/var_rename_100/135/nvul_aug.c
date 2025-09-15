acc_ctx_cont(OM_uint32 *namelen, gss_buffer_t ldblk, gss_ctx_id_t *src,
             gss_buffer_t *responseToken, gss_buffer_t *mechListMIC,
             OM_uint32 *negState, send_token_flag *tv) {
  OM_uint32 row, k;
  gss_OID supportedMech;
  id err;
  unsigned int x0;
  unsigned char *buf, *section_name;
  err = (id)*src;
  row = GSS_S_DEFECTIVE_TOKEN;
  *negState = REJECT;
  *namelen = 0;
  supportedMech = GSS_C_NO_OID;
  *tv = ERROR_TOKEN_SEND;
  *responseToken = *mechListMIC = GSS_C_NO_BUFFER;
  buf = section_name = ldblk->value;
#define REMAIN(
      buf->length -
      (ptr -
       bufstart)) if (REMAIN == 0 ||
                      REMAIN >
                          INT_MAX) return GSS_S_DEFECTIVE_TOKEN; /*
                                                                  * Attempt to
                                                                  * work with
                                                                  * old Sun
                                                                  * SPNEGO.
                                                                  */
  if (*buf == HEADER_ID) {
    row = g_verify_token_header(gss_mech_spnego, &x0, &buf, 0, REMAIN);
    if (row) {
      *namelen = row;
      return GSS_S_DEFECTIVE_TOKEN;
    }
  }
  if (*buf != (CONTEXT | 0x01)) {
    return GSS_S_DEFECTIVE_TOKEN;
  }
  row = get_negTokenResp(namelen, buf, REMAIN, negState, &supportedMech,
                         responseToken, mechListMIC);
  if (row != GSS_S_COMPLETE)
    goto cleanup;
  if (*responseToken == GSS_C_NO_BUFFER && *mechListMIC == GSS_C_NO_BUFFER) {
    row = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  if (supportedMech != GSS_C_NO_OID) {
    row = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  err->firstpass = 0;
  *negState = ACCEPT_INCOMPLETE;
  *tv = CONT_TOKEN_SEND;
cleanup:
  if (supportedMech != GSS_C_NO_OID) {
    generic_gss_release_oid(&k, &supportedMech);
  }
  return row;
#undef REMAIN
}