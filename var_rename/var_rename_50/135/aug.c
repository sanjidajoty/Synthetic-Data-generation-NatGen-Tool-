acc_ctx_cont(OM_uint32 *minstat, gss_buffer_t result, gss_ctx_id_t *format,
             gss_buffer_t *responseToken, gss_buffer_t *mechListMIC,
             OM_uint32 *negState, send_token_flag *return_token) {
  OM_uint32 count, tmpmin;
  gss_OID supportedMech;
  hdr in;
  unsigned int len;
  unsigned char *ptr, *iter;
  in = (hdr)*format;
  count = GSS_S_DEFECTIVE_TOKEN;
  *negState = REJECT;
  *minstat = 0;
  supportedMech = GSS_C_NO_OID;
  *return_token = ERROR_TOKEN_SEND;
  *responseToken = *mechListMIC = GSS_C_NO_BUFFER;
  ptr = iter = result->value;
#define REMAIN(
      buf->length -
      (ptr -
       bufstart)) if (REMAIN >
                      INT_MAX) return GSS_S_DEFECTIVE_TOKEN; /*
                                                              * Attempt to work
                                                              * with old Sun
                                                              * SPNEGO.
                                                              */
  if (*ptr == HEADER_ID) {
    count = g_verify_token_header(gss_mech_spnego, &len, &ptr, 0, REMAIN);
    if (count) {
      *minstat = count;
      return GSS_S_DEFECTIVE_TOKEN;
    }
  }
  if (*ptr != (CONTEXT | 0x01)) {
    return GSS_S_DEFECTIVE_TOKEN;
  }
  count = get_negTokenResp(minstat, ptr, REMAIN, negState, &supportedMech,
                           responseToken, mechListMIC);
  if (count != GSS_S_COMPLETE)
    goto cleanup;
  if (*responseToken == GSS_C_NO_BUFFER && *mechListMIC == GSS_C_NO_BUFFER) {
    count = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  if (supportedMech != GSS_C_NO_OID) {
    count = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  in->firstpass = 0;
  *negState = ACCEPT_INCOMPLETE;
  *return_token = CONT_TOKEN_SEND;
cleanup:
  if (supportedMech != GSS_C_NO_OID) {
    generic_gss_release_oid(&tmpmin, &supportedMech);
  }
  return count;
#undef REMAIN
}