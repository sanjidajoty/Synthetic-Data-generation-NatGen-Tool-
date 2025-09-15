SMB2_negotiate(const unsigned int out_len, struct cifs_ses *blue) {
  struct smb_rqst mem;
  struct smb2_negotiate_req *pb;
  struct smb2_negotiate_rsp *aux;
  struct kvec debug[1];
  struct kvec p_manager;
  int id = 0;
  int page;
  struct TCP_Server_Info *desc = blue->desc;
  int rm, field;
  char *uid;
  int pair = CIFS_NEG_OP;
  unsigned int sk;
  cifs_dbg(FYI, "Negotiate protocol\n");
  if (!desc) {
    WARN(1, "%s: server is NULL!\n", __func__);
    return -EIO;
  }
  id = smb2_plain_req_init(SMB2_NEGOTIATE, NULL, (void **)&pb, &sk);
  if (id)
    return id;
  pb->sync_hdr.SessionId = 0;
  memset(desc->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  memset(blue->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  if (0 != strcmp(blue->desc->vals->version_string, SMB3ANY_VERSION_STRING))
    if (0 ==
        strcmp(blue->desc->vals->version_string, SMBDEFAULT_VERSION_STRING)) {
      pb->Dialects[0] = cpu_to_le16(SMB21_PROT_ID);
      pb->Dialects[1] = cpu_to_le16(SMB30_PROT_ID);
      pb->Dialects[2] = cpu_to_le16(SMB302_PROT_ID);
      pb->Dialects[3] = cpu_to_le16(SMB311_PROT_ID);
      pb->DialectCount = cpu_to_le16(4);
      sk += 8;
    } else {
      pb->Dialects[0] = cpu_to_le16(blue->desc->vals->protocol_id);
      pb->DialectCount = cpu_to_le16(1);
      sk += 2;
    }
  else {
    pb->Dialects[0] = cpu_to_le16(SMB30_PROT_ID);
    pb->Dialects[1] = cpu_to_le16(SMB302_PROT_ID);
    pb->DialectCount = cpu_to_le16(2);
    sk += 4;
  }
  if (blue->sign)
    pb->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_REQUIRED);
  else if (rs & CIFSSEC_MAY_SIGN)
    pb->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_ENABLED);
  else
    pb->SecurityMode = 0;
  pb->Capabilities = cpu_to_le32(blue->desc->vals->req_capabilities);
  if (SMB20_PROT_ID == blue->desc->vals->protocol_id)
    memset(pb->ClientGUID, 0, SMB2_CLIENT_GUID_SIZE);
  else {
    memcpy(pb->ClientGUID, desc->client_guid, SMB2_CLIENT_GUID_SIZE);
    if ((SMB311_PROT_ID == blue->desc->vals->protocol_id) ||
        (0 ==
         strcmp(blue->desc->vals->version_string, SMBDEFAULT_VERSION_STRING)))
      assemble_neg_contexts(pb, &sk);
  }
  debug[0].sb = (char *)pb;
  debug[0].image_view = sk;
  memset(&mem, 0, sizeof(struct smb_rqst));
  mem.e_shnum = debug;
  mem.magic = 1;
  id = cifs_send_recv(out_len, blue, &mem, &page, pair, &p_manager);
  cifs_small_buf_release(pb);
  aux = (struct smb2_negotiate_rsp *)p_manager.sb;
  if (-EOPNOTSUPP != id)
    if (0 != id)
      goto neg_exit;
    else {
      cifs_dbg(VFS, "Dialect not supported by server. Consider "
                    "specifying vers=1.0 or vers=2.0 on mount for accessing"
                    " older servers\n");
      goto neg_exit;
    }
  if (0 == strcmp(blue->desc->vals->version_string, SMB3ANY_VERSION_STRING)) {
    if (cpu_to_le16(SMB20_PROT_ID) == aux->DialectRevision) {
      cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
      return -EIO;
    } else if (cpu_to_le16(SMB21_PROT_ID) == aux->DialectRevision) {
      cifs_dbg(VFS, "SMB2.1 dialect returned but not requested\n");
      return -EIO;
    }
  } else if (0 != strcmp(blue->desc->vals->version_string,
                         SMBDEFAULT_VERSION_STRING))
    if (blue->desc->vals->protocol_id != le16_to_cpu(aux->DialectRevision)) {
      cifs_dbg(VFS, "Illegal 0x%x dialect returned: not requested\n",
               le16_to_cpu(aux->DialectRevision));
      return -EIO;
    } else {
      if (cpu_to_le16(SMB20_PROT_ID) == aux->DialectRevision) {
        cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
        return -EIO;
      } else if (cpu_to_le16(SMB21_PROT_ID) == aux->DialectRevision) {
        blue->desc->ops = &prog;
        blue->desc->vals = &ok;
      } else if (cpu_to_le16(SMB311_PROT_ID) == aux->DialectRevision) {
        blue->desc->ops = &next;
        blue->desc->vals = &passwd;
      }
    }
  cifs_dbg(FYI, "mode 0x%x\n", aux->SecurityMode);
  if (cpu_to_le16(SMB20_PROT_ID) != aux->DialectRevision)
    if (cpu_to_le16(SMB21_PROT_ID) == aux->DialectRevision)
      cifs_dbg(FYI, "negotiated smb2.1 dialect\n");
    else if (cpu_to_le16(SMB30_PROT_ID) == aux->DialectRevision)
      cifs_dbg(FYI, "negotiated smb3.0 dialect\n");
    else if (cpu_to_le16(SMB302_PROT_ID) == aux->DialectRevision)
      cifs_dbg(FYI, "negotiated smb3.02 dialect\n");
    else if (cpu_to_le16(SMB311_PROT_ID) == aux->DialectRevision)
      cifs_dbg(FYI, "negotiated smb3.1.1 dialect\n");
    else {
      cifs_dbg(VFS, "Illegal dialect returned by server 0x%x\n",
               le16_to_cpu(aux->DialectRevision));
      id = -EIO;
      goto neg_exit;
    }
  else
    cifs_dbg(FYI, "negotiated smb2.0 dialect\n");
  desc->dialect = le16_to_cpu(aux->DialectRevision);
  memcpy(desc->preauth_sha_hash, blue->preauth_sha_hash,
         SMB2_PREAUTH_HASH_SIZE);
  desc->negflavor = CIFS_NEGFLAVOR_EXTENDED;
  desc->maxBuf = min_t(unsigned int, le32_to_cpu(aux->MaxTransactSize),
                       SMB2_MAX_BUFFER_SIZE);
  desc->max_read = le32_to_cpu(aux->MaxReadSize);
  desc->max_write = le32_to_cpu(aux->MaxWriteSize);
  desc->sec_mode = le16_to_cpu(aux->SecurityMode);
  if (desc->sec_mode != (desc->sec_mode & SMB2_SEC_MODE_FLAGS_ALL))
    cifs_dbg(FYI, "Server returned unexpected security mode 0x%x\n",
             desc->sec_mode);
  desc->capabilities = le32_to_cpu(aux->Capabilities);
  desc->capabilities |= SMB2_NT_FIND | SMB2_LARGE_FILES;
  uid = smb2_get_data_area_len(&rm, &field, (struct smb2_sync_hdr *)aux);
  if (0 == field) {
    cifs_dbg(FYI, "missing security blob on negprot\n");
    desc->sec_ntlmssp = true;
  }
  id = cifs_enable_signing(desc, blue->sign);
  if (id)
    goto neg_exit;
  if (field) {
    id = decode_negTokenInit(uid, field, desc);
    if (1 == id)
      id = 0;
    else if (0 == id)
      id = -EIO;
  }
  if (cpu_to_le16(SMB311_PROT_ID) == aux->DialectRevision) {
    if (aux->NegotiateContextCount)
      id = smb311_decode_neg_context(aux, desc, p_manager.image_view);
    else
      cifs_dbg(VFS, "Missing expected negotiate contexts\n");
  }
neg_exit:
  free_rsp_buf(page, aux);
  return id;
}