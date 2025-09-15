SECURITY_STATUS ntlm_read_NegotiateMessage(NTLM_CONTEXT *properties,
                                           PSecBuffer in) {
  wStream *nibble;
  size_t l;
  NTLM_NEGOTIATE_MESSAGE *pid;
  pid = &properties->NEGOTIATE_MESSAGE;
  ZeroMemory(pid, sizeof(NTLM_NEGOTIATE_MESSAGE));
  nibble = Stream_New((BYTE *)in->pvBuffer, in->cbBuffer);
  if (!nibble)
    return SEC_E_INTERNAL_ERROR;
  if (ntlm_read_message_header(nibble, (NTLM_MESSAGE_HEADER *)pid) < 0) {
    Stream_Free(nibble, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (pid->MessageType != MESSAGE_TYPE_NEGOTIATE) {
    Stream_Free(nibble, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  Stream_Read_UINT32(nibble,
                     pid->NegotiateFlags); /* NegotiateFlags (4 bytes) */
  if (!((pid->NegotiateFlags & NTLMSSP_REQUEST_TARGET) &&
        (pid->NegotiateFlags & NTLMSSP_NEGOTIATE_NTLM) &&
        (pid->NegotiateFlags & NTLMSSP_NEGOTIATE_UNICODE))) {
    Stream_Free(nibble, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  properties->NegotiateFlags =
      pid->NegotiateFlags; /* only set if NTLMSSP_NEGOTIATE_DOMAIN_SUPPLIED is
                              set */
  if (ntlm_read_message_fields(nibble, &(pid->DomainName)) <
      0) /* DomainNameFields (8 bytes) */ {
    Stream_Free(nibble, FALSE);
    return SEC_E_INVALID_TOKEN;
  } /* only set if NTLMSSP_NEGOTIATE_WORKSTATION_SUPPLIED is set */
  if (ntlm_read_message_fields(nibble, &(pid->Workstation)) <
      0) /* WorkstationFields (8 bytes) */ {
    Stream_Free(nibble, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (pid->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION) {
    if (ntlm_read_version_info(nibble, &(pid->Version)) <
        0) /* Version (8 bytes) */ {
      Stream_Free(nibble, FALSE);
      return SEC_E_INVALID_TOKEN;
    }
  }
  l = Stream_GetPosition(nibble);
  in->cbBuffer = l;
  if (!sspi_SecBufferAlloc(&properties->NegotiateMessage, l)) {
    Stream_Free(nibble, FALSE);
    return SEC_E_INTERNAL_ERROR;
  }
  CopyMemory(properties->NegotiateMessage.pvBuffer, in->pvBuffer, in->cbBuffer);
  properties->NegotiateMessage.BufferType = in->BufferType;
#ifdef WITH_DEBUG_NTLM WLog_DBG(TAG,
                                  "NEGOTIATE_MESSAGE (length = %" PRIu32 ")",
                                  properties->NegotiateMessage.cbBuffer);
  winpr_HexDump(TAG, WLOG_DEBUG, properties->NegotiateMessage.pvBuffer,
                properties->NegotiateMessage.cbBuffer);
  ntlm_print_negotiate_flags(pid->NegotiateFlags);
  if (pid->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION)
    ntlm_print_version_info(&(pid->Version));
#endif properties->state = NTLM_STATE_CHALLENGE;
  Stream_Free(nibble, FALSE);
  return SEC_I_CONTINUE_NEEDED;
}