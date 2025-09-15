SECURITY_STATUS ntlm_read_NegotiateMessage(NTLM_CONTEXT *pi,
                                           PSecBuffer maxcount) {
  wStream *dir;
  size_t length;
  NTLM_NEGOTIATE_MESSAGE *message;
  message = &pi->NEGOTIATE_MESSAGE;
  ZeroMemory(message, sizeof(NTLM_NEGOTIATE_MESSAGE));
  dir = Stream_New((BYTE *)maxcount->pvBuffer, maxcount->cbBuffer);
  if (!dir)
    return SEC_E_INTERNAL_ERROR;
  if (ntlm_read_message_header(dir, (NTLM_MESSAGE_HEADER *)message) < 0) {
    Stream_Free(dir, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (message->MessageType != MESSAGE_TYPE_NEGOTIATE) {
    Stream_Free(dir, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  Stream_Read_UINT32(dir,
                     message->NegotiateFlags); /* NegotiateFlags (4 bytes) */
  if (!((message->NegotiateFlags & NTLMSSP_REQUEST_TARGET) &&
        (message->NegotiateFlags & NTLMSSP_NEGOTIATE_NTLM) &&
        (message->NegotiateFlags & NTLMSSP_NEGOTIATE_UNICODE))) {
    Stream_Free(dir, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  pi->NegotiateFlags =
      message->NegotiateFlags; /* only set if NTLMSSP_NEGOTIATE_DOMAIN_SUPPLIED
                                  is set */
  if (ntlm_read_message_fields(dir, &(message->DomainName)) <
      0) /* DomainNameFields (8 bytes) */ {
    Stream_Free(dir, FALSE);
    return SEC_E_INVALID_TOKEN;
  } /* only set if NTLMSSP_NEGOTIATE_WORKSTATION_SUPPLIED is set */
  if (ntlm_read_message_fields(dir, &(message->Workstation)) <
      0) /* WorkstationFields (8 bytes) */ {
    Stream_Free(dir, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (message->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION) {
    if (ntlm_read_version_info(dir, &(message->Version)) <
        0) /* Version (8 bytes) */ {
      Stream_Free(dir, FALSE);
      return SEC_E_INVALID_TOKEN;
    }
  }
  length = Stream_GetPosition(dir);
  maxcount->cbBuffer = length;
  if (!sspi_SecBufferAlloc(&pi->NegotiateMessage, length)) {
    Stream_Free(dir, FALSE);
    return SEC_E_INTERNAL_ERROR;
  }
  CopyMemory(pi->NegotiateMessage.pvBuffer, maxcount->pvBuffer,
             maxcount->cbBuffer);
  pi->NegotiateMessage.BufferType = maxcount->BufferType;
#ifdef WITH_DEBUG_NTLM WLog_DBG(TAG,
                                  "NEGOTIATE_MESSAGE (length = %" PRIu32 ")",
                                  pi->NegotiateMessage.cbBuffer);
  winpr_HexDump(TAG, WLOG_DEBUG, pi->NegotiateMessage.pvBuffer,
                pi->NegotiateMessage.cbBuffer);
  ntlm_print_negotiate_flags(message->NegotiateFlags);
  if (message->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION)
    ntlm_print_version_info(&(message->Version));
#endif pi->state = NTLM_STATE_CHALLENGE;
  Stream_Free(dir, FALSE);
  return SEC_I_CONTINUE_NEEDED;
}