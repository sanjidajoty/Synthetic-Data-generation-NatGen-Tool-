SMB2_negotiate(const unsigned int key, struct cifs_ses *ses) {
  struct smb_rqst env;
  struct smb2_negotiate_req *token;
  struct smb2_negotiate_rsp *rbin;
  struct kvec iov[1];
  struct kvec rsp_iov;
  int profile = 0;
  int resp_buftype;
  struct TCP_Server_Info *xid = ses->xid;
  int indexes, blob_length;
  char *security_blob;
  int obj = CIFS_NEG_OP;
  unsigned int total_len;
  cifs_dbg(FYI, "Negotiate protocol\n");
  if (!xid) {
    WARN(1, "%s: server is NULL!\n", __func__);
    return -EIO;
  }
  profile =
      smb2_plain_req_init(SMB2_NEGOTIATE, NULL, (void **)&token, &total_len);
  if (profile)
    return profile;
  token->sync_hdr.SessionId = 0;
  memset(xid->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  memset(ses->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  if (0 != strcmp(ses->xid->vals->version_string, SMB3ANY_VERSION_STRING))
    if (0 ==
        strcmp(ses->xid->vals->version_string, SMBDEFAULT_VERSION_STRING)) {
      token->Dialects[0] = cpu_to_le16(SMB21_PROT_ID);
      token->Dialects[1] = cpu_to_le16(SMB30_PROT_ID);
      token->Dialects[2] = cpu_to_le16(SMB302_PROT_ID);
      token->Dialects[3] = cpu_to_le16(SMB311_PROT_ID);
      token->DialectCount = cpu_to_le16(4);
      total_len += 8;
    } else {
      token->Dialects[0] = cpu_to_le16(ses->xid->vals->protocol_id);
      token->DialectCount = cpu_to_le16(1);
      total_len += 2;
    }
  else {
    token->Dialects[0] = cpu_to_le16(SMB30_PROT_ID);
    token->Dialects[1] = cpu_to_le16(SMB302_PROT_ID);
    token->DialectCount = cpu_to_le16(2);
    total_len += 4;
  }
  if (ses->sign)
    token->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_REQUIRED);
  else if (j & CIFSSEC_MAY_SIGN)
    token->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_ENABLED);
  else
    token->SecurityMode = 0;
  token->Capabilities = cpu_to_le32(ses->xid->vals->req_capabilities);
  if (SMB20_PROT_ID == ses->xid->vals->protocol_id)
    memset(token->ClientGUID, 0, SMB2_CLIENT_GUID_SIZE);
  else {
    memcpy(token->ClientGUID, xid->client_guid, SMB2_CLIENT_GUID_SIZE);
    if ((ses->xid->vals->protocol_id == SMB311_PROT_ID) ||
        (strcmp(ses->xid->vals->version_string, SMBDEFAULT_VERSION_STRING) ==
         0))
      assemble_neg_contexts(token, &total_len);
  }
  iov[0].iov_base = (char *)token;
  iov[0].quantum_type = total_len;
  memset(&env, 0, sizeof(struct smb_rqst));
  env.rq_iov = iov;
  env.rq_nvec = 1;
  profile = cifs_send_recv(key, ses, &env, &resp_buftype, obj, &rsp_iov);
  cifs_small_buf_release(token);
  rbin = (struct smb2_negotiate_rsp *)rsp_iov.iov_base;
  if (-EOPNOTSUPP != profile)
    if (0 != profile)
      goto neg_exit;
    else {
      cifs_dbg(VFS, "Dialect not supported by server. Consider "
                    "specifying vers=1.0 or vers=2.0 on mount for accessing"
                    " older servers\n");
      goto neg_exit;
    }
  if (0 == strcmp(ses->xid->vals->version_string, SMB3ANY_VERSION_STRING)) {
    if (cpu_to_le16(SMB20_PROT_ID) == rbin->DialectRevision) {
      cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
      return -EIO;
    } else if (rbin->DialectRevision == cpu_to_le16(SMB21_PROT_ID)) {
      cifs_dbg(VFS, "SMB2.1 dialect returned but not requested\n");
      return -EIO;
    }
  } else if (0 !=
             strcmp(ses->xid->vals->version_string, SMBDEFAULT_VERSION_STRING))
    if (le16_to_cpu(rbin->DialectRevision) != ses->xid->vals->protocol_id) {
      cifs_dbg(VFS, "Illegal 0x%x dialect returned: not requested\n",
               le16_to_cpu(rbin->DialectRevision));
      return -EIO;
    } else {
      if (rbin->DialectRevision == cpu_to_le16(SMB20_PROT_ID)) {
        cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
        return -EIO;
      } else if (rbin->DialectRevision == cpu_to_le16(SMB21_PROT_ID)) {
        ses->xid->ops = &idx;
        ses->xid->vals = &smb21_values;
      } else if (rbin->DialectRevision == cpu_to_le16(SMB311_PROT_ID)) {
        ses->xid->ops = &dev;
        ses->xid->vals = &smb311_values;
      }
    }
  cifs_dbg(FYI, "mode 0x%x\n", rbin->SecurityMode);
  if (cpu_to_le16(SMB20_PROT_ID) != rbin->DialectRevision)
    if (cpu_to_le16(SMB21_PROT_ID) == rbin->DialectRevision)
      cifs_dbg(FYI, "negotiated smb2.1 dialect\n");
    else if (rbin->DialectRevision == cpu_to_le16(SMB30_PROT_ID))
      cifs_dbg(FYI, "negotiated smb3.0 dialect\n");
    else if (rbin->DialectRevision == cpu_to_le16(SMB302_PROT_ID))
      cifs_dbg(FYI, "negotiated smb3.02 dialect\n");
    else if (rbin->DialectRevision == cpu_to_le16(SMB311_PROT_ID))
      cifs_dbg(FYI, "negotiated smb3.1.1 dialect\n");
    else {
      cifs_dbg(VFS, "Illegal dialect returned by server 0x%x\n",
               le16_to_cpu(rbin->DialectRevision));
      profile = -EIO;
      goto neg_exit;
    }
  else
    cifs_dbg(FYI, "negotiated smb2.0 dialect\n");
  xid->dialect = le16_to_cpu(rbin->DialectRevision);
  memcpy(xid->preauth_sha_hash, ses->preauth_sha_hash, SMB2_PREAUTH_HASH_SIZE);
  xid->negflavor = CIFS_NEGFLAVOR_EXTENDED;
  xid->maxBuf = min_t(unsigned int, le32_to_cpu(rbin->MaxTransactSize),
                      SMB2_MAX_BUFFER_SIZE);
  xid->max_read = le32_to_cpu(rbin->MaxReadSize);
  xid->max_write = le32_to_cpu(rbin->MaxWriteSize);
  xid->sec_mode = le16_to_cpu(rbin->SecurityMode);
  if (xid->sec_mode != (xid->sec_mode & SMB2_SEC_MODE_FLAGS_ALL))
    cifs_dbg(FYI, "Server returned unexpected security mode 0x%x\n",
             xid->sec_mode);
  xid->capabilities = le32_to_cpu(rbin->Capabilities);
  xid->capabilities |= SMB2_NT_FIND | SMB2_LARGE_FILES;
  security_blob = smb2_get_data_area_len(&indexes, &blob_length,
                                         (struct smb2_sync_hdr *)rbin);
  if (0 == blob_length) {
    cifs_dbg(FYI, "missing security blob on negprot\n");
    xid->sec_ntlmssp = true;
  }
  profile = cifs_enable_signing(xid, ses->sign);
  if (profile)
    goto neg_exit;
  if (blob_length) {
    profile = decode_negTokenInit(security_blob, blob_length, xid);
    if (profile == 1)
      profile = 0;
    else if (profile == 0)
      profile = -EIO;
  }
  if (cpu_to_le16(SMB311_PROT_ID) == rbin->DialectRevision) {
    if (rbin->NegotiateContextCount)
      profile = smb311_decode_neg_context(rbin, xid, rsp_iov.quantum_type);
    else
      cifs_dbg(VFS, "Missing expected negotiate contexts\n");
  }
neg_exit:
  free_rsp_buf(resp_buftype, rbin);
  return profile;
}