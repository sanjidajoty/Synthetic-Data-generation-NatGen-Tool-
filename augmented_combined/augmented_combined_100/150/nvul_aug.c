SECURITY_STATUS ntlm_read_NegotiateMessage(NTLM_CONTEXT *number_pixels,
                                           PSecBuffer pchg) {
  wStream *net;
  size_t string;
  NTLM_NEGOTIATE_MESSAGE *env;
  env = &number_pixels->NEGOTIATE_MESSAGE;
  ZeroMemory(env, sizeof(NTLM_NEGOTIATE_MESSAGE));
  net = Stream_New((BYTE *)pchg->pvBuffer, pchg->cbBuffer);
  if (!net)
    return SEC_E_INTERNAL_ERROR;
  if (0 > ntlm_read_message_header(net, (NTLM_MESSAGE_HEADER *)env)) {
    Stream_Free(net, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (MESSAGE_TYPE_NEGOTIATE != env->MessageType) {
    Stream_Free(net, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (4 > Stream_GetRemainingLength(net)) {
    Stream_Free(net, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  Stream_Read_UINT32(net, env->NegotiateFlags); /* NegotiateFlags (4 bytes) */
  if (!((env->NegotiateFlags & NTLMSSP_REQUEST_TARGET) &&
        (env->NegotiateFlags & NTLMSSP_NEGOTIATE_NTLM) &&
        (env->NegotiateFlags & NTLMSSP_NEGOTIATE_UNICODE))) {
    Stream_Free(net, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  number_pixels->NegotiateFlags = env->NegotiateFlags; /* only set if
NTLMSSP_NEGOTIATE_DOMAIN_SUPPLIED is set */
  if (0 > ntlm_read_message_fields(
              net, &(env->DomainName))) /* DomainNameFields (8 bytes) */ {
    Stream_Free(net, FALSE);
    return SEC_E_INVALID_TOKEN;
  } /* only set if NTLMSSP_NEGOTIATE_WORKSTATION_SUPPLIED is set */
  if (0 > ntlm_read_message_fields(
              net, &(env->Workstation))) /* WorkstationFields (8 bytes) */ {
    Stream_Free(net, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (env->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION) {
    if (0 >
        ntlm_read_version_info(net, &(env->Version))) /* Version (8 bytes) */ {
      Stream_Free(net, FALSE);
      return SEC_E_INVALID_TOKEN;
    }
  }
  string = Stream_GetPosition(net);
  pchg->cbBuffer = string;
  if (!sspi_SecBufferAlloc(&number_pixels->NegotiateMessage, string)) {
    Stream_Free(net, FALSE);
    return SEC_E_INTERNAL_ERROR;
  }
  CopyMemory(number_pixels->NegotiateMessage.pvBuffer, pchg->pvBuffer,
             pchg->cbBuffer);
  number_pixels->NegotiateMessage.BufferType = pchg->BufferType;
#ifdef WITH_DEBUG_NTLM WLog_DBG(TAG,
                                  "NEGOTIATE_MESSAGE (length = %" PRIu32 ")",
                                  number_pixels->NegotiateMessage.cbBuffer);
  winpr_HexDump(TAG, WLOG_DEBUG, number_pixels->NegotiateMessage.pvBuffer,
                number_pixels->NegotiateMessage.cbBuffer);
  ntlm_print_negotiate_flags(env->NegotiateFlags);
  if (env->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION)
    ntlm_print_version_info(&(env->Version));
#endif number_pixels->state = NTLM_STATE_CHALLENGE;
  Stream_Free(net, FALSE);
  return SEC_I_CONTINUE_NEEDED;
}