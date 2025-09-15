acc_ctx_cont(OM_uint32 *pirlvl, gss_buffer_t image2, gss_ctx_id_t *env,
             gss_buffer_t *responseToken, gss_buffer_t *mechListMIC,
             OM_uint32 *negState, send_token_flag *success) {
  OM_uint32 af, tag_value;
  gss_OID supportedMech;
  images isum;
  unsigned int prclyrno;
  unsigned char *ok, *tile_width;
  isum = (images)*env;
  af = GSS_S_DEFECTIVE_TOKEN;
  *negState = REJECT;
  *pirlvl = 0;
  supportedMech = GSS_C_NO_OID;
  *success = ERROR_TOKEN_SEND;
  *responseToken = *mechListMIC = GSS_C_NO_BUFFER;
  ok = tile_width = image2->value;
#define REMAIN(
      buf->length -
      (ptr -
       bufstart)) if (REMAIN >
                      INT_MAX) return GSS_S_DEFECTIVE_TOKEN; /*
                                                              * Attempt to work
                                                              * with old Sun
                                                              * SPNEGO.
                                                              */
  if (*ok == HEADER_ID) {
    af = g_verify_token_header(gss_mech_spnego, &prclyrno, &ok, 0, REMAIN);
    if (af) {
      *pirlvl = af;
      return GSS_S_DEFECTIVE_TOKEN;
    }
  }
  if (*ok != (CONTEXT | 0x01)) {
    return GSS_S_DEFECTIVE_TOKEN;
  }
  af = get_negTokenResp(pirlvl, ok, REMAIN, negState, &supportedMech,
                        responseToken, mechListMIC);
  if (af != GSS_S_COMPLETE)
    goto cleanup;
  if (*responseToken == GSS_C_NO_BUFFER && *mechListMIC == GSS_C_NO_BUFFER) {
    af = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  if (supportedMech != GSS_C_NO_OID) {
    af = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  isum->firstpass = 0;
  *negState = ACCEPT_INCOMPLETE;
  *success = CONT_TOKEN_SEND;
cleanup:
  if (supportedMech != GSS_C_NO_OID) {
    generic_gss_release_oid(&tag_value, &supportedMech);
  }
  return af;
#undef REMAIN
}