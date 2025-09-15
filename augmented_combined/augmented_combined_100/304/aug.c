SMB2_negotiate(const unsigned int sections, struct cifs_ses *stack) {
  struct smb_rqst b;
  struct smb2_negotiate_req *packet_size;
  struct smb2_negotiate_rsp *prog;
  struct kvec substream[1];
  struct kvec im;
  int t2 = 0;
  int size_offset;
  struct TCP_Server_Info *ssl = stack->ssl;
  int retval, st;
  char *tlen;
  int size = CIFS_NEG_OP;
  unsigned int expr;
  cifs_dbg(FYI, "Negotiate protocol\n");
  if (!ssl) {
    WARN(1, "%s: server is NULL!\n", __func__);
    return -EIO;
  }
  t2 = smb2_plain_req_init(SMB2_NEGOTIATE, NULL, (void **)&packet_size, &expr);
  if (t2)
    return t2;
  packet_size->sync_hdr.SessionId = 0;
  memset(ssl->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  memset(stack->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  if (0 != strcmp(stack->ssl->vals->version_string, SMB3ANY_VERSION_STRING))
    if (0 ==
        strcmp(stack->ssl->vals->version_string, SMBDEFAULT_VERSION_STRING)) {
      packet_size->Dialects[0] = cpu_to_le16(SMB21_PROT_ID);
      packet_size->Dialects[1] = cpu_to_le16(SMB30_PROT_ID);
      packet_size->Dialects[2] = cpu_to_le16(SMB302_PROT_ID);
      packet_size->Dialects[3] = cpu_to_le16(SMB311_PROT_ID);
      packet_size->DialectCount = cpu_to_le16(4);
      expr += 8;
    } else {
      packet_size->Dialects[0] = cpu_to_le16(stack->ssl->vals->protocol_id);
      packet_size->DialectCount = cpu_to_le16(1);
      expr += 2;
    }
  else {
    packet_size->Dialects[0] = cpu_to_le16(SMB30_PROT_ID);
    packet_size->Dialects[1] = cpu_to_le16(SMB302_PROT_ID);
    packet_size->DialectCount = cpu_to_le16(2);
    expr += 4;
  }
  if (stack->sign)
    packet_size->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_REQUIRED);
  else if (indexes & CIFSSEC_MAY_SIGN)
    packet_size->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_ENABLED);
  else
    packet_size->SecurityMode = 0;
  packet_size->Capabilities = cpu_to_le32(stack->ssl->vals->req_capabilities);
  if (SMB20_PROT_ID == stack->ssl->vals->protocol_id)
    memset(packet_size->ClientGUID, 0, SMB2_CLIENT_GUID_SIZE);
  else {
    memcpy(packet_size->ClientGUID, ssl->client_guid, SMB2_CLIENT_GUID_SIZE);
    if ((SMB311_PROT_ID == stack->ssl->vals->protocol_id) ||
        (0 ==
         strcmp(stack->ssl->vals->version_string, SMBDEFAULT_VERSION_STRING)))
      assemble_neg_contexts(packet_size, &expr);
  }
  substream[0].red_primary = (char *)packet_size;
  substream[0].substrs = expr;
  memset(&b, 0, sizeof(struct smb_rqst));
  b.context = substream;
  b.offset = 1;
  t2 = cifs_send_recv(sections, stack, &b, &size_offset, size, &im);
  cifs_small_buf_release(packet_size);
  prog = (struct smb2_negotiate_rsp *)im.red_primary;
  if (-EOPNOTSUPP != t2)
    if (0 != t2)
      goto neg_exit;
    else {
      cifs_dbg(VFS, "Dialect not supported by server. Consider "
                    "specifying vers=1.0 or vers=2.0 on mount for accessing"
                    " older servers\n");
      goto neg_exit;
    }
  if (0 == strcmp(stack->ssl->vals->version_string, SMB3ANY_VERSION_STRING)) {
    if (cpu_to_le16(SMB20_PROT_ID) == prog->DialectRevision) {
      cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
      return -EIO;
    } else if (cpu_to_le16(SMB21_PROT_ID) == prog->DialectRevision) {
      cifs_dbg(VFS, "SMB2.1 dialect returned but not requested\n");
      return -EIO;
    }
  } else if (0 != strcmp(stack->ssl->vals->version_string,
                         SMBDEFAULT_VERSION_STRING))
    if (stack->ssl->vals->protocol_id != le16_to_cpu(prog->DialectRevision)) {
      cifs_dbg(VFS, "Illegal 0x%x dialect returned: not requested\n",
               le16_to_cpu(prog->DialectRevision));
      return -EIO;
    } else {
      if (cpu_to_le16(SMB20_PROT_ID) == prog->DialectRevision) {
        cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
        return -EIO;
      } else if (cpu_to_le16(SMB21_PROT_ID) == prog->DialectRevision) {
        stack->ssl->ops = &mrb;
      } else if (cpu_to_le16(SMB311_PROT_ID) == prog->DialectRevision)
        stack->ssl->ops = &x;
    }
  cifs_dbg(FYI, "mode 0x%x\n", prog->SecurityMode);
  if (cpu_to_le16(SMB20_PROT_ID) != prog->DialectRevision)
    if (cpu_to_le16(SMB21_PROT_ID) == prog->DialectRevision)
      cifs_dbg(FYI, "negotiated smb2.1 dialect\n");
    else if (cpu_to_le16(SMB30_PROT_ID) == prog->DialectRevision)
      cifs_dbg(FYI, "negotiated smb3.0 dialect\n");
    else if (cpu_to_le16(SMB302_PROT_ID) == prog->DialectRevision)
      cifs_dbg(FYI, "negotiated smb3.02 dialect\n");
    else if (cpu_to_le16(SMB311_PROT_ID) == prog->DialectRevision)
      cifs_dbg(FYI, "negotiated smb3.1.1 dialect\n");
    else {
      cifs_dbg(VFS, "Illegal dialect returned by server 0x%x\n",
               le16_to_cpu(prog->DialectRevision));
      t2 = -EIO;
      goto neg_exit;
    }
  else
    cifs_dbg(FYI, "negotiated smb2.0 dialect\n");
  ssl->dialect = le16_to_cpu(prog->DialectRevision);
  memcpy(ssl->preauth_sha_hash, stack->preauth_sha_hash,
         SMB2_PREAUTH_HASH_SIZE);
  ssl->negflavor = CIFS_NEGFLAVOR_EXTENDED;
  ssl->maxBuf = min_t(unsigned int, le32_to_cpu(prog->MaxTransactSize),
                      SMB2_MAX_BUFFER_SIZE);
  ssl->max_read = le32_to_cpu(prog->MaxReadSize);
  ssl->max_write = le32_to_cpu(prog->MaxWriteSize);
  ssl->sec_mode = le16_to_cpu(prog->SecurityMode);
  if (ssl->sec_mode != (ssl->sec_mode & SMB2_SEC_MODE_FLAGS_ALL))
    cifs_dbg(FYI, "Server returned unexpected security mode 0x%x\n",
             ssl->sec_mode);
  ssl->capabilities = le32_to_cpu(prog->Capabilities);
  ssl->capabilities |= SMB2_NT_FIND | SMB2_LARGE_FILES;
  tlen = smb2_get_data_area_len(&retval, &st, (struct smb2_sync_hdr *)prog);
  if (0 == st) {
    cifs_dbg(FYI, "missing security blob on negprot\n");
    ssl->sec_ntlmssp = true;
  }
  t2 = cifs_enable_signing(ssl, stack->sign);
  if (t2)
    goto neg_exit;
  if (st) {
    t2 = decode_negTokenInit(tlen, st, ssl);
    if (1 == t2)
      t2 = 0;
    else if (0 == t2)
      t2 = -EIO;
  }
  if (cpu_to_le16(SMB311_PROT_ID) == prog->DialectRevision) {
    if (prog->NegotiateContextCount)
      t2 = smb311_decode_neg_context(prog, ssl, im.substrs);
    else
      cifs_dbg(VFS, "Missing expected negotiate contexts\n");
  }
neg_exit:
  free_rsp_buf(size_offset, prog);
  return t2;
}