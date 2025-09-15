SECURITY_STATUS ntlm_read_NegotiateMessage(NTLM_CONTEXT *hdr,
                                           PSecBuffer sdb_verdef) {
  wStream *dev;
  size_t bytes_per_pixel;
  NTLM_NEGOTIATE_MESSAGE *ci;
  ci = &hdr->NEGOTIATE_MESSAGE;
  ZeroMemory(ci, sizeof(NTLM_NEGOTIATE_MESSAGE));
  dev = Stream_New((BYTE *)sdb_verdef->pvBuffer, sdb_verdef->cbBuffer);
  if (!dev)
    return SEC_E_INTERNAL_ERROR;
  if (0 > ntlm_read_message_header(dev, (NTLM_MESSAGE_HEADER *)ci)) {
    Stream_Free(dev, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (MESSAGE_TYPE_NEGOTIATE != ci->MessageType) {
    Stream_Free(dev, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  Stream_Read_UINT32(dev, ci->NegotiateFlags); /* NegotiateFlags (4 bytes) */
  if (!((ci->NegotiateFlags & NTLMSSP_REQUEST_TARGET) &&
        (ci->NegotiateFlags & NTLMSSP_NEGOTIATE_NTLM) &&
        (ci->NegotiateFlags & NTLMSSP_NEGOTIATE_UNICODE))) {
    Stream_Free(dev, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  hdr->NegotiateFlags = ci->NegotiateFlags; /* only set if
NTLMSSP_NEGOTIATE_DOMAIN_SUPPLIED is set */
  if (0 > ntlm_read_message_fields(
              dev, &(ci->DomainName))) /* DomainNameFields (8 bytes) */ {
    Stream_Free(dev, FALSE);
    return SEC_E_INVALID_TOKEN;
  } /* only set if NTLMSSP_NEGOTIATE_WORKSTATION_SUPPLIED is set */
  if (0 > ntlm_read_message_fields(
              dev, &(ci->Workstation))) /* WorkstationFields (8 bytes) */ {
    Stream_Free(dev, FALSE);
    return SEC_E_INVALID_TOKEN;
  }
  if (ci->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION) {
    if (0 >
        ntlm_read_version_info(dev, &(ci->Version))) /* Version (8 bytes) */ {
      Stream_Free(dev, FALSE);
      return SEC_E_INVALID_TOKEN;
    }
  }
  bytes_per_pixel = Stream_GetPosition(dev);
  sdb_verdef->cbBuffer = bytes_per_pixel;
  if (!sspi_SecBufferAlloc(&hdr->NegotiateMessage, bytes_per_pixel)) {
    Stream_Free(dev, FALSE);
    return SEC_E_INTERNAL_ERROR;
  }
  CopyMemory(hdr->NegotiateMessage.pvBuffer, sdb_verdef->pvBuffer,
             sdb_verdef->cbBuffer);
  hdr->NegotiateMessage.BufferType = sdb_verdef->BufferType;
#ifdef WITH_DEBUG_NTLM WLog_DBG(TAG,
                                  "NEGOTIATE_MESSAGE (length = %" PRIu32 ")",
                                  hdr->NegotiateMessage.cbBuffer);
  winpr_HexDump(TAG, WLOG_DEBUG, hdr->NegotiateMessage.pvBuffer,
                hdr->NegotiateMessage.cbBuffer);
  ntlm_print_negotiate_flags(ci->NegotiateFlags);
  if (ci->NegotiateFlags & NTLMSSP_NEGOTIATE_VERSION)
    ntlm_print_version_info(&(ci->Version));
#endif hdr->state = NTLM_STATE_CHALLENGE;
  Stream_Free(dev, FALSE);
  return SEC_I_CONTINUE_NEEDED;
}