SECURITY_STATUS ntlm_read_NegotiateMessage(NTLM_CONTEXT *packet_size,
                                           PSecBuffer tv) {
  wStream *max;
  size_t alpha;
  NTLM_NEGOTIATE_MESSAGE *vma;
  vma = &packet_size->NEGOTIATE_MESSAGE;
  ZeroMemory(vma, sizeof(NTLM_NEGOTIATE_MESSAGE));
  max = Stream_New((BYTE *)tv->pvBuffer, tv->cbBuffer);
  if (!max)
    return SEC_E_INTERNAL_ERROR;
  if (ntlm_read_message_header(max, (NTLM_MESSAGE_HEADER *)vma) < 0) {
    Stream_Free(max, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (vma->MessageType != MESSAGE_TYPE_NEGOTIATE) {
    Stream_Free(max, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (Stream_GetRemainingLength(max) < 4) {
    Stream_Free(max, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  Stream_Read_UINT32(max, vma->NegotiateFlags); /* NegotiateFlags (4 bytes) */
  if (!((vma->NegotiateFlags & NTLMSSP_REQUEST_TARGET) &&
        (vma->NegotiateFlags & NTLMSSP_NEGOTIATE_NTLM) &&
        (vma->NegotiateFlags & NTLMSSP_NEGOTIATE_UNICODE))) {
    Stream_Free(max, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  packet_size->NegotiateFlags =
      vma->NegotiateFlags; /* only set if NTLMSSP_NEGOTIATE_DOMAIN_SUPPLIED is
                              set */
  if (ntlm_read_message_fields(max, &(vma->DomainName)) <
      0) /* DomainNameFields (8 bytes) */ {
    Stream_Free(max, FALSE);
    return SEC_E_INVALID_TOKEN;
  } /* only set if NTLMSSP_NEGOTIATE_WORKSTATION_SUPPLIED is set */
  if (ntlm_read_message_fields(max, &(vma->Workstation)) <
      0) /* WorkstationFields (8 bytes) */ {
    Stream_Free(max, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (vma->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION) {
    if (ntlm_read_version_info(max, &(vma->Version)) <
        0) /* Version (8 bytes) */ {
      Stream_Free(max, FALSE);
      return SEC_E_INVALID_TOKEN;
    }
  }
  alpha = Stream_GetPosition(max);
  tv->cbBuffer = alpha;
  if (!sspi_SecBufferAlloc(&packet_size->NegotiateMessage, alpha)) {
    Stream_Free(max, FALSE);
    return SEC_E_INTERNAL_ERROR;
  }
  CopyMemory(packet_size->NegotiateMessage.pvBuffer, tv->pvBuffer,
             tv->cbBuffer);
  packet_size->NegotiateMessage.BufferType = tv->BufferType;
#ifdef WITH_DEBUG_NTLM WLog_DBG(TAG,
                                  "NEGOTIATE_MESSAGE (length = %" PRIu32 ")",
                                  packet_size->NegotiateMessage.cbBuffer);
  winpr_HexDump(TAG, WLOG_DEBUG, packet_size->NegotiateMessage.pvBuffer,
                packet_size->NegotiateMessage.cbBuffer);
  ntlm_print_negotiate_flags(vma->NegotiateFlags);
  if (vma->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION)
    ntlm_print_version_info(&(vma->Version));
#endif packet_size->state = NTLM_STATE_CHALLENGE;
  Stream_Free(max, FALSE);
  return SEC_I_CONTINUE_NEEDED;
}