acc_ctx_cont(OM_uint32 *text, gss_buffer_t pixel_value, gss_ctx_id_t *j,
             gss_buffer_t *responseToken, gss_buffer_t *mechListMIC,
             OM_uint32 *negState, send_token_flag *context) {
  OM_uint32 stream, old;
  gss_OID supportedMech;
  one pixel_info;
  unsigned int sp;
  unsigned char *sin_family, *mng_info;
  pixel_info = (one)*j;
  stream = GSS_S_DEFECTIVE_TOKEN;
  *negState = REJECT;
  *text = 0;
  supportedMech = GSS_C_NO_OID;
  *context = ERROR_TOKEN_SEND;
  *responseToken = *mechListMIC = GSS_C_NO_BUFFER;
  sin_family = mng_info = pixel_value->value;
#define REMAIN(
      pixel_value->length -
      (sin_family -
       mng_info)) if (INT_MAX <
                      REMAIN) return GSS_S_DEFECTIVE_TOKEN; /*
                                                             * Attempt to work
                                                             * with old Sun
                                                             * SPNEGO.
                                                             */
  if (*sin_family == HEADER_ID) {
    stream =
        g_verify_token_header(gss_mech_spnego, &sp, &sin_family, 0, REMAIN);
    if (stream) {
      *text = stream;
      return GSS_S_DEFECTIVE_TOKEN;
    }
  }
  if ((CONTEXT | 0x01) != *sin_family) {
    return GSS_S_DEFECTIVE_TOKEN;
  }
  stream = get_negTokenResp(text, sin_family, REMAIN, negState, &supportedMech,
                            responseToken, mechListMIC);
  if (GSS_S_COMPLETE != stream)
    goto cleanup;
  if (GSS_C_NO_BUFFER == *responseToken && GSS_C_NO_BUFFER == *mechListMIC) {
    stream = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  if (GSS_C_NO_OID != supportedMech) {
    stream = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  pixel_info->firstpass = 0;
  *negState = ACCEPT_INCOMPLETE;
  *context = CONT_TOKEN_SEND;
cleanup:
  if (GSS_C_NO_OID != supportedMech) {
    generic_gss_release_oid(&old, &supportedMech);
  }
  return stream;
#undef REMAIN
}