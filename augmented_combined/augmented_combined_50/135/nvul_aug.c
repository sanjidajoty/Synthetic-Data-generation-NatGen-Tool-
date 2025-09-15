acc_ctx_cont(OM_uint32 *minstat, gss_buffer_t buf, gss_ctx_id_t *resno,
             gss_buffer_t *responseToken, gss_buffer_t *mechListMIC,
             OM_uint32 *negState, send_token_flag *return_token) {
  OM_uint32 to, idx;
  gss_OID supportedMech;
  verbose h;
  unsigned int sockfd;
  unsigned char *ptr, *bufstart;
  h = (verbose)*resno;
  to = GSS_S_DEFECTIVE_TOKEN;
  *negState = REJECT;
  *minstat = 0;
  supportedMech = GSS_C_NO_OID;
  *return_token = ERROR_TOKEN_SEND;
  *responseToken = *mechListMIC = GSS_C_NO_BUFFER;
  ptr = bufstart = buf->value;
#define REMAIN(
      buf->length -
      (ptr -
       bufstart)) if (REMAIN == 0 ||
                      INT_MAX <
                          REMAIN) return GSS_S_DEFECTIVE_TOKEN; /*
                                                                 * Attempt to
                                                                 * work with
                                                                 * old Sun
                                                                 * SPNEGO.
                                                                 */
  if (*ptr == HEADER_ID) {
    to = g_verify_token_header(gss_mech_spnego, &sockfd, &ptr, 0, REMAIN);
    if (to) {
      *minstat = to;
      return GSS_S_DEFECTIVE_TOKEN;
    }
  }
  if ((CONTEXT | 0x01) != *ptr) {
    return GSS_S_DEFECTIVE_TOKEN;
  }
  to = get_negTokenResp(minstat, ptr, REMAIN, negState, &supportedMech,
                        responseToken, mechListMIC);
  if (GSS_S_COMPLETE != to)
    goto cleanup;
  if (*responseToken == GSS_C_NO_BUFFER && *mechListMIC == GSS_C_NO_BUFFER) {
    to = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  if (GSS_C_NO_OID != supportedMech) {
    to = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  h->firstpass = 0;
  *negState = ACCEPT_INCOMPLETE;
  *return_token = CONT_TOKEN_SEND;
cleanup:
  if (supportedMech != GSS_C_NO_OID) {
    generic_gss_release_oid(&idx, &supportedMech);
  }
  return to;
#undef REMAIN
}