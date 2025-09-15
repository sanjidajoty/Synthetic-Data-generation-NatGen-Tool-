acc_ctx_cont(OM_uint32 *e, gss_buffer_t buf, gss_ctx_id_t *section,
             gss_buffer_t *responseToken, gss_buffer_t *mechListMIC,
             OM_uint32 *negState, send_token_flag *zfree) {
  OM_uint32 logging, tmpmin;
  gss_OID supportedMech;
  spnego_gss_ctx_id_t sc;
  unsigned int ns;
  unsigned char *index, *bufstart;
  sc = (spnego_gss_ctx_id_t)*section;
  logging = GSS_S_DEFECTIVE_TOKEN;
  *negState = REJECT;
  *e = 0;
  supportedMech = GSS_C_NO_OID;
  *zfree = ERROR_TOKEN_SEND;
  *responseToken = *mechListMIC = GSS_C_NO_BUFFER;
  index = bufstart = buf->value;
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
  if (*index == HEADER_ID) {
    logging = g_verify_token_header(gss_mech_spnego, &ns, &index, 0, REMAIN);
    if (logging) {
      *e = logging;
      return GSS_S_DEFECTIVE_TOKEN;
    }
  }
  if (*index != (CONTEXT | 0x01)) {
    return GSS_S_DEFECTIVE_TOKEN;
  }
  logging = get_negTokenResp(e, index, REMAIN, negState, &supportedMech,
                             responseToken, mechListMIC);
  if (logging != GSS_S_COMPLETE)
    goto cleanup;
  if (*responseToken == GSS_C_NO_BUFFER && *mechListMIC == GSS_C_NO_BUFFER) {
    logging = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  if (supportedMech != GSS_C_NO_OID) {
    logging = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  sc->firstpass = 0;
  *negState = ACCEPT_INCOMPLETE;
  *zfree = CONT_TOKEN_SEND;
cleanup:
  if (supportedMech != GSS_C_NO_OID) {
    generic_gss_release_oid(&tmpmin, &supportedMech);
  }
  return logging;
#undef REMAIN
}