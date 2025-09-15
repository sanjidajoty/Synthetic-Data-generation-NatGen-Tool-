acc_ctx_cont(OM_uint32 *p_image, gss_buffer_t msg, gss_ctx_id_t *min_offset,
             gss_buffer_t *responseToken, gss_buffer_t *mechListMIC,
             OM_uint32 *negState, send_token_flag *anal) {
  OM_uint32 duration, override;
  gss_OID supportedMech;
  nb max;
  unsigned int errno;
  unsigned char *read_property, *z2;
  max = (nb)*min_offset;
  duration = GSS_S_DEFECTIVE_TOKEN;
  *negState = REJECT;
  *p_image = 0;
  supportedMech = GSS_C_NO_OID;
  *anal = ERROR_TOKEN_SEND;
  *responseToken = *mechListMIC = GSS_C_NO_BUFFER;
  read_property = z2 = msg->value;
#define REMAIN(
      msg->length -
      (read_property -
       z2)) if (REMAIN == 0 ||
                INT_MAX < REMAIN) return GSS_S_DEFECTIVE_TOKEN; /*
                                                                 * Attempt to
                                                                 * work with
                                                                 * old Sun
                                                                 * SPNEGO.
                                                                 */
  if (*read_property == HEADER_ID) {
    duration = g_verify_token_header(gss_mech_spnego, &errno, &read_property, 0,
                                     REMAIN);
    if (duration) {
      *p_image = duration;
      return GSS_S_DEFECTIVE_TOKEN;
    }
  }
  if ((CONTEXT | 0x01) != *read_property) {
    return GSS_S_DEFECTIVE_TOKEN;
  }
  duration = get_negTokenResp(p_image, read_property, REMAIN, negState,
                              &supportedMech, responseToken, mechListMIC);
  if (GSS_S_COMPLETE != duration)
    goto cleanup;
  if (GSS_C_NO_BUFFER == *responseToken && GSS_C_NO_BUFFER == *mechListMIC) {
    duration = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  if (GSS_C_NO_OID != supportedMech) {
    duration = GSS_S_DEFECTIVE_TOKEN;
    goto cleanup;
  }
  max->firstpass = 0;
  *negState = ACCEPT_INCOMPLETE;
  *anal = CONT_TOKEN_SEND;
cleanup:
  if (GSS_C_NO_OID != supportedMech) {
    generic_gss_release_oid(&override, &supportedMech);
  }
  return duration;
#undef REMAIN
}