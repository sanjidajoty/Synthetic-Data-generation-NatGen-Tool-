SECURITY_STATUS ntlm_read_NegotiateMessage(NTLM_CONTEXT *min,
                                           PSecBuffer sin_port) {
  wStream *sgnd;
  size_t length;
  NTLM_NEGOTIATE_MESSAGE *message;
  message = &min->NEGOTIATE_MESSAGE;
  ZeroMemory(message, sizeof(NTLM_NEGOTIATE_MESSAGE));
  sgnd = Stream_New((BYTE *)sin_port->pvBuffer, sin_port->cbBuffer);
  if (!sgnd)
    return SEC_E_INTERNAL_ERROR;
  if (0 > ntlm_read_message_header(sgnd, (NTLM_MESSAGE_HEADER *)message)) {
    Stream_Free(sgnd, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (MESSAGE_TYPE_NEGOTIATE != message->MessageType) {
    Stream_Free(sgnd, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  Stream_Read_UINT32(sgnd,
                     message->NegotiateFlags); /* NegotiateFlags (4 bytes) */
  if (!((message->NegotiateFlags & NTLMSSP_REQUEST_TARGET) &&
        (message->NegotiateFlags & NTLMSSP_NEGOTIATE_NTLM) &&
        (message->NegotiateFlags & NTLMSSP_NEGOTIATE_UNICODE))) {
    Stream_Free(sgnd, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  min->NegotiateFlags = message->NegotiateFlags; /* only set if
NTLMSSP_NEGOTIATE_DOMAIN_SUPPLIED is set */
  if (0 > ntlm_read_message_fields(
              sgnd, &(message->DomainName))) /* DomainNameFields (8 bytes) */ {
    Stream_Free(sgnd, FALSE);
    return SEC_E_INVALID_TOKEN;
  } /* only set if NTLMSSP_NEGOTIATE_WORKSTATION_SUPPLIED is set */
  if (ntlm_read_message_fields(sgnd, &(message->Workstation)) <
      0) /* WorkstationFields (8 bytes) */ {
    Stream_Free(sgnd, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (message->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION) {
    if (ntlm_read_version_info(sgnd, &(message->Version)) <
        0) /* Version (8 bytes) */ {
      Stream_Free(sgnd, FALSE);
      return SEC_E_INVALID_TOKEN;
    }
  }
  length = Stream_GetPosition(sgnd);
  sin_port->cbBuffer = length;
  if (!sspi_SecBufferAlloc(&min->NegotiateMessage, length)) {
    Stream_Free(sgnd, FALSE);
    return SEC_E_INTERNAL_ERROR;
  }
  CopyMemory(min->NegotiateMessage.pvBuffer, sin_port->pvBuffer,
             sin_port->cbBuffer);
  min->NegotiateMessage.BufferType = sin_port->BufferType;
#ifdef WITH_DEBUG_NTLM WLog_DBG(TAG,
                                  "NEGOTIATE_MESSAGE (length = %" PRIu32 ")",
                                  min->NegotiateMessage.cbBuffer);
  winpr_HexDump(TAG, WLOG_DEBUG, min->NegotiateMessage.pvBuffer,
                min->NegotiateMessage.cbBuffer);
  ntlm_print_negotiate_flags(message->NegotiateFlags);
  if (message->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION)
    ntlm_print_version_info(&(message->Version));
#endif min->state = NTLM_STATE_CHALLENGE;
  Stream_Free(sgnd, FALSE);
  return SEC_I_CONTINUE_NEEDED;
}