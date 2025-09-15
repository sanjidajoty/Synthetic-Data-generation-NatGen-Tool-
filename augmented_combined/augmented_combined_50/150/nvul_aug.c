SECURITY_STATUS ntlm_read_NegotiateMessage(NTLM_CONTEXT *hdr,
                                           PSecBuffer zalloc) {
  wStream *s;
  size_t length;
  NTLM_NEGOTIATE_MESSAGE *data;
  data = &hdr->NEGOTIATE_MESSAGE;
  ZeroMemory(data, sizeof(NTLM_NEGOTIATE_MESSAGE));
  s = Stream_New((BYTE *)zalloc->pvBuffer, zalloc->cbBuffer);
  if (!s)
    return SEC_E_INTERNAL_ERROR;
  if (0 > ntlm_read_message_header(s, (NTLM_MESSAGE_HEADER *)data)) {
    Stream_Free(s, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (MESSAGE_TYPE_NEGOTIATE != data->MessageType) {
    Stream_Free(s, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (4 > Stream_GetRemainingLength(s)) {
    Stream_Free(s, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  Stream_Read_UINT32(s, data->NegotiateFlags); /* NegotiateFlags (4 bytes) */
  if (!((data->NegotiateFlags & NTLMSSP_REQUEST_TARGET) &&
        (data->NegotiateFlags & NTLMSSP_NEGOTIATE_NTLM) &&
        (data->NegotiateFlags & NTLMSSP_NEGOTIATE_UNICODE))) {
    Stream_Free(s, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  hdr->NegotiateFlags = data->NegotiateFlags; /* only set if
NTLMSSP_NEGOTIATE_DOMAIN_SUPPLIED is set */
  if (ntlm_read_message_fields(s, &(data->DomainName)) <
      0) /* DomainNameFields (8 bytes) */ {
    Stream_Free(s, FALSE);
    return SEC_E_INVALID_TOKEN;
  } /* only set if NTLMSSP_NEGOTIATE_WORKSTATION_SUPPLIED is set */
  if (ntlm_read_message_fields(s, &(data->Workstation)) <
      0) /* WorkstationFields (8 bytes) */ {
    Stream_Free(s, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (data->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION) {
    if (ntlm_read_version_info(s, &(data->Version)) <
        0) /* Version (8 bytes) */ {
      Stream_Free(s, FALSE);
      return SEC_E_INVALID_TOKEN;
    }
  }
  length = Stream_GetPosition(s);
  zalloc->cbBuffer = length;
  if (!sspi_SecBufferAlloc(&hdr->NegotiateMessage, length)) {
    Stream_Free(s, FALSE);
    return SEC_E_INTERNAL_ERROR;
  }
  CopyMemory(hdr->NegotiateMessage.pvBuffer, zalloc->pvBuffer,
             zalloc->cbBuffer);
  hdr->NegotiateMessage.BufferType = zalloc->BufferType;
#ifdef WITH_DEBUG_NTLM WLog_DBG(TAG,
                                  "NEGOTIATE_MESSAGE (length = %" PRIu32 ")",
                                  hdr->NegotiateMessage.cbBuffer);
  winpr_HexDump(TAG, WLOG_DEBUG, hdr->NegotiateMessage.pvBuffer,
                hdr->NegotiateMessage.cbBuffer);
  ntlm_print_negotiate_flags(data->NegotiateFlags);
  if (data->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION)
    ntlm_print_version_info(&(data->Version));
#endif hdr->state = NTLM_STATE_CHALLENGE;
  Stream_Free(s, FALSE);
  return SEC_I_CONTINUE_NEEDED;
}