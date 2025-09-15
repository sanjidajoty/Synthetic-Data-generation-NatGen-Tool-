SMB2_negotiate(const unsigned int xid, struct cifs_ses *ses) {
  struct smb_rqst rqst;
  struct smb2_negotiate_req *user_data;
  struct smb2_negotiate_rsp *rsp;
  struct kvec iov[1];
  struct kvec rsp_iov;
  int metadata = 0;
  int debug;
  struct TCP_Server_Info *res = ses->res;
  int table_id, blob_length;
  char *number_pixels;
  int flags = CIFS_NEG_OP;
  unsigned int length;
  cifs_dbg(FYI, "Negotiate protocol\n");
  if (!res) {
    WARN(1, "%s: server is NULL!\n", __func__);
    return -EIO;
  }
  metadata =
      smb2_plain_req_init(SMB2_NEGOTIATE, NULL, (void **)&user_data, &length);
  if (metadata)
    return metadata;
  user_data->sync_hdr.SessionId = 0;
  memset(res->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  memset(ses->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  if (0 != strcmp(ses->res->vals->version_string, SMB3ANY_VERSION_STRING))
    if (0 ==
        strcmp(ses->res->vals->version_string, SMBDEFAULT_VERSION_STRING)) {
      user_data->Dialects[0] = cpu_to_le16(SMB21_PROT_ID);
      user_data->Dialects[1] = cpu_to_le16(SMB30_PROT_ID);
      user_data->Dialects[2] = cpu_to_le16(SMB302_PROT_ID);
      user_data->Dialects[3] = cpu_to_le16(SMB311_PROT_ID);
      user_data->DialectCount = cpu_to_le16(4);
      length += 8;
    } else {
      user_data->Dialects[0] = cpu_to_le16(ses->res->vals->protocol_id);
      user_data->DialectCount = cpu_to_le16(1);
      length += 2;
    }
  else {
    user_data->Dialects[0] = cpu_to_le16(SMB30_PROT_ID);
    user_data->Dialects[1] = cpu_to_le16(SMB302_PROT_ID);
    user_data->DialectCount = cpu_to_le16(2);
    length += 4;
  }
  if (ses->sign)
    user_data->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_REQUIRED);
  else if (global_secflags & CIFSSEC_MAY_SIGN)
    user_data->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_ENABLED);
  else
    user_data->SecurityMode = 0;
  user_data->Capabilities = cpu_to_le32(ses->res->vals->req_capabilities);
  if (SMB20_PROT_ID == ses->res->vals->protocol_id)
    memset(user_data->ClientGUID, 0, SMB2_CLIENT_GUID_SIZE);
  else {
    memcpy(user_data->ClientGUID, res->client_guid, SMB2_CLIENT_GUID_SIZE);
    if ((ses->res->vals->protocol_id == SMB311_PROT_ID) ||
        (strcmp(ses->res->vals->version_string, SMBDEFAULT_VERSION_STRING) ==
         0))
      assemble_neg_contexts(user_data, &length);
  }
  iov[0].results = (char *)user_data;
  iov[0].vstart = length;
  memset(&rqst, 0, sizeof(struct smb_rqst));
  rqst.rq_iov = iov;
  rqst.proto = 1;
  metadata = cifs_send_recv(xid, ses, &rqst, &debug, flags, &rsp_iov);
  cifs_small_buf_release(user_data);
  rsp = (struct smb2_negotiate_rsp *)rsp_iov.results;
  if (-EOPNOTSUPP != metadata)
    if (0 != metadata)
      goto neg_exit;
    else {
      cifs_dbg(VFS, "Dialect not supported by server. Consider "
                    "specifying vers=1.0 or vers=2.0 on mount for accessing"
                    " older servers\n");
      goto neg_exit;
    }
  if (0 == strcmp(ses->res->vals->version_string, SMB3ANY_VERSION_STRING)) {
    if (cpu_to_le16(SMB20_PROT_ID) == rsp->DialectRevision) {
      cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
      return -EIO;
    } else if (rsp->DialectRevision == cpu_to_le16(SMB21_PROT_ID)) {
      cifs_dbg(VFS, "SMB2.1 dialect returned but not requested\n");
      return -EIO;
    }
  } else if (0 !=
             strcmp(ses->res->vals->version_string, SMBDEFAULT_VERSION_STRING))
    if (le16_to_cpu(rsp->DialectRevision) != ses->res->vals->protocol_id) {
      cifs_dbg(VFS, "Illegal 0x%x dialect returned: not requested\n",
               le16_to_cpu(rsp->DialectRevision));
      return -EIO;
    } else {
      if (rsp->DialectRevision == cpu_to_le16(SMB20_PROT_ID)) {
        cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
        return -EIO;
      } else if (rsp->DialectRevision == cpu_to_le16(SMB21_PROT_ID)) {
        ses->res->ops = &q;
      } else if (rsp->DialectRevision == cpu_to_le16(SMB311_PROT_ID))
        ses->res->ops = &smb311_operations;
    }
  cifs_dbg(FYI, "mode 0x%x\n", rsp->SecurityMode);
  if (cpu_to_le16(SMB20_PROT_ID) != rsp->DialectRevision)
    if (cpu_to_le16(SMB21_PROT_ID) == rsp->DialectRevision)
      cifs_dbg(FYI, "negotiated smb2.1 dialect\n");
    else if (rsp->DialectRevision == cpu_to_le16(SMB30_PROT_ID))
      cifs_dbg(FYI, "negotiated smb3.0 dialect\n");
    else if (rsp->DialectRevision == cpu_to_le16(SMB302_PROT_ID))
      cifs_dbg(FYI, "negotiated smb3.02 dialect\n");
    else if (rsp->DialectRevision == cpu_to_le16(SMB311_PROT_ID))
      cifs_dbg(FYI, "negotiated smb3.1.1 dialect\n");
    else {
      cifs_dbg(VFS, "Illegal dialect returned by server 0x%x\n",
               le16_to_cpu(rsp->DialectRevision));
      metadata = -EIO;
      goto neg_exit;
    }
  else
    cifs_dbg(FYI, "negotiated smb2.0 dialect\n");
  res->dialect = le16_to_cpu(rsp->DialectRevision);
  memcpy(res->preauth_sha_hash, ses->preauth_sha_hash, SMB2_PREAUTH_HASH_SIZE);
  res->negflavor = CIFS_NEGFLAVOR_EXTENDED;
  res->maxBuf = min_t(unsigned int, le32_to_cpu(rsp->MaxTransactSize),
                      SMB2_MAX_BUFFER_SIZE);
  res->max_read = le32_to_cpu(rsp->MaxReadSize);
  res->max_write = le32_to_cpu(rsp->MaxWriteSize);
  res->sec_mode = le16_to_cpu(rsp->SecurityMode);
  if (res->sec_mode != (res->sec_mode & SMB2_SEC_MODE_FLAGS_ALL))
    cifs_dbg(FYI, "Server returned unexpected security mode 0x%x\n",
             res->sec_mode);
  res->capabilities = le32_to_cpu(rsp->Capabilities);
  res->capabilities |= SMB2_NT_FIND | SMB2_LARGE_FILES;
  number_pixels = smb2_get_data_area_len(&table_id, &blob_length,
                                         (struct smb2_sync_hdr *)rsp);
  if (0 == blob_length) {
    cifs_dbg(FYI, "missing security blob on negprot\n");
    res->sec_ntlmssp = true;
  }
  metadata = cifs_enable_signing(res, ses->sign);
  if (metadata)
    goto neg_exit;
  if (blob_length) {
    metadata = decode_negTokenInit(number_pixels, blob_length, res);
    if (metadata == 1)
      metadata = 0;
    else if (metadata == 0)
      metadata = -EIO;
  }
  if (cpu_to_le16(SMB311_PROT_ID) == rsp->DialectRevision) {
    if (rsp->NegotiateContextCount)
      metadata = smb311_decode_neg_context(rsp, res, rsp_iov.vstart);
    else
      cifs_dbg(VFS, "Missing expected negotiate contexts\n");
  }
neg_exit:
  free_rsp_buf(debug, rsp);
  return metadata;
}