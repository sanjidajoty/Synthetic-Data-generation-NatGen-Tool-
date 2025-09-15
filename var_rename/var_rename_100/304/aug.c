SMB2_negotiate(const unsigned int ch, struct cifs_ses *from) {
  struct smb_rqst fmt;
  struct smb2_negotiate_req *y0;
  struct smb2_negotiate_rsp *s_addr;
  struct kvec number_colors[1];
  struct kvec vector;
  int csum = 0;
  int signature;
  struct TCP_Server_Info *iov_len = from->iov_len;
  int text, option;
  char *samples_per_pixel;
  int im = CIFS_NEG_OP;
  unsigned int z;
  cifs_dbg(FYI, "Negotiate protocol\n");
  if (!iov_len) {
    WARN(1, "%s: server is NULL!\n", __func__);
    return -EIO;
  }
  csum = smb2_plain_req_init(SMB2_NEGOTIATE, NULL, (void **)&y0, &z);
  if (csum)
    return csum;
  y0->sync_hdr.SessionId = 0;
  memset(iov_len->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  memset(from->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  if (strcmp(from->iov_len->vals->version_string, SMB3ANY_VERSION_STRING) ==
      0) {
    y0->Dialects[0] = cpu_to_le16(SMB30_PROT_ID);
    y0->Dialects[1] = cpu_to_le16(SMB302_PROT_ID);
    y0->DialectCount = cpu_to_le16(2);
    z += 4;
  } else if (strcmp(from->iov_len->vals->version_string,
                    SMBDEFAULT_VERSION_STRING) == 0) {
    y0->Dialects[0] = cpu_to_le16(SMB21_PROT_ID);
    y0->Dialects[1] = cpu_to_le16(SMB30_PROT_ID);
    y0->Dialects[2] = cpu_to_le16(SMB302_PROT_ID);
    y0->Dialects[3] = cpu_to_le16(SMB311_PROT_ID);
    y0->DialectCount = cpu_to_le16(4);
    z += 8;
  } else { /* otherwise send specific dialect */
    y0->Dialects[0] = cpu_to_le16(from->iov_len->vals->protocol_id);
    y0->DialectCount = cpu_to_le16(1);
    z += 2;
  } /* only one of SMB2 signing flags may be set in SMB2 request */
  if (from->sign)
    y0->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_REQUIRED);
  else if (sdb_parent & CIFSSEC_MAY_SIGN)
    y0->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_ENABLED);
  else
    y0->SecurityMode = 0;
  y0->Capabilities = cpu_to_le32(
      from->iov_len->vals
          ->req_capabilities); /* ClientGUID must be zero for SMB2.02 dialect */
  if (from->iov_len->vals->protocol_id == SMB20_PROT_ID)
    memset(y0->ClientGUID, 0, SMB2_CLIENT_GUID_SIZE);
  else {
    memcpy(y0->ClientGUID, iov_len->client_guid, SMB2_CLIENT_GUID_SIZE);
    if ((from->iov_len->vals->protocol_id == SMB311_PROT_ID) ||
        (strcmp(from->iov_len->vals->version_string,
                SMBDEFAULT_VERSION_STRING) == 0))
      assemble_neg_contexts(y0, &z);
  }
  number_colors[0].options = (char *)y0;
  number_colors[0].ptr = z;
  memset(&fmt, 0, sizeof(struct smb_rqst));
  fmt.dexdump = number_colors;
  fmt.bit = 1;
  csum = cifs_send_recv(ch, from, &fmt, &signature, im, &vector);
  cifs_small_buf_release(y0);
  s_addr =
      (struct smb2_negotiate_rsp *)vector
          .options; /*
                     * No tcon so can't do
                     * cifs_stats_inc(&tcon->stats.smb2_stats.smb2_com_fail[SMB2...]);
                     */
  if (csum == -EOPNOTSUPP) {
    cifs_dbg(VFS, "Dialect not supported by server. Consider "
                  "specifying vers=1.0 or vers=2.0 on mount for accessing"
                  " older servers\n");
    goto neg_exit;
  } else if (csum != 0)
    goto neg_exit;
  if (strcmp(from->iov_len->vals->version_string, SMB3ANY_VERSION_STRING) ==
      0) {
    if (s_addr->DialectRevision == cpu_to_le16(SMB20_PROT_ID)) {
      cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
      return -EIO;
    } else if (s_addr->DialectRevision == cpu_to_le16(SMB21_PROT_ID)) {
      cifs_dbg(VFS, "SMB2.1 dialect returned but not requested\n");
      return -EIO;
    }
  } else if (strcmp(from->iov_len->vals->version_string,
                    SMBDEFAULT_VERSION_STRING) == 0) {
    if (s_addr->DialectRevision == cpu_to_le16(SMB20_PROT_ID)) {
      cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
      return -EIO;
    } else if (s_addr->DialectRevision ==
               cpu_to_le16(SMB21_PROT_ID)) { /* ops set to 3.0 by default for
                                                default so update */
      from->iov_len->ops = &pirlvl;
    } else if (s_addr->DialectRevision == cpu_to_le16(SMB311_PROT_ID))
      from->iov_len->ops = &e_shnum;
  } else if (le16_to_cpu(s_addr->DialectRevision) !=
             from->iov_len->vals
                 ->protocol_id) { /* if requested single dialect ensure returned
                                     dialect matched */
    cifs_dbg(VFS, "Illegal 0x%x dialect returned: not requested\n",
             le16_to_cpu(s_addr->DialectRevision));
    return -EIO;
  }
  cifs_dbg(FYI, "mode 0x%x\n", s_addr->SecurityMode);
  if (s_addr->DialectRevision == cpu_to_le16(SMB20_PROT_ID))
    cifs_dbg(FYI, "negotiated smb2.0 dialect\n");
  else if (s_addr->DialectRevision == cpu_to_le16(SMB21_PROT_ID))
    cifs_dbg(FYI, "negotiated smb2.1 dialect\n");
  else if (s_addr->DialectRevision == cpu_to_le16(SMB30_PROT_ID))
    cifs_dbg(FYI, "negotiated smb3.0 dialect\n");
  else if (s_addr->DialectRevision == cpu_to_le16(SMB302_PROT_ID))
    cifs_dbg(FYI, "negotiated smb3.02 dialect\n");
  else if (s_addr->DialectRevision == cpu_to_le16(SMB311_PROT_ID))
    cifs_dbg(FYI, "negotiated smb3.1.1 dialect\n");
  else {
    cifs_dbg(VFS, "Illegal dialect returned by server 0x%x\n",
             le16_to_cpu(s_addr->DialectRevision));
    csum = -EIO;
    goto neg_exit;
  }
  iov_len->dialect = le16_to_cpu(
      s_addr->DialectRevision); /*
                                 * Keep a copy of the hash after negprot. This
                                 * hash will be the starting hash value for all
                                 * sessions made from this server.
                                 */
  memcpy(iov_len->preauth_sha_hash, from->preauth_sha_hash,
         SMB2_PREAUTH_HASH_SIZE); /* SMB2 only has an extended negflavor */
  iov_len->negflavor =
      CIFS_NEGFLAVOR_EXTENDED; /* set it to the maximum buffer size value we can
                                  send with 1 credit */
  iov_len->maxBuf = min_t(unsigned int, le32_to_cpu(s_addr->MaxTransactSize),
                          SMB2_MAX_BUFFER_SIZE);
  iov_len->max_read = le32_to_cpu(s_addr->MaxReadSize);
  iov_len->max_write = le32_to_cpu(s_addr->MaxWriteSize);
  iov_len->sec_mode = le16_to_cpu(s_addr->SecurityMode);
  if ((iov_len->sec_mode & SMB2_SEC_MODE_FLAGS_ALL) != iov_len->sec_mode)
    cifs_dbg(FYI, "Server returned unexpected security mode 0x%x\n",
             iov_len->sec_mode);
  iov_len->capabilities =
      le32_to_cpu(s_addr->Capabilities); /* Internal types */
  iov_len->capabilities |= SMB2_NT_FIND | SMB2_LARGE_FILES;
  samples_per_pixel =
      smb2_get_data_area_len(
          &text, &option,
          (struct smb2_sync_hdr *)
              s_addr); /*
                        * See MS-SMB2 section 2.2.4: if no blob, client picks
                        *default which for us will be ses->sectype = RawNTLMSSP;
                        * but for time being this is our only auth choice so
                        *doesn't matter. We just found a server which sets blob
                        *length to zero expecting raw.
                        */
  if (option == 0) {
    cifs_dbg(FYI, "missing security blob on negprot\n");
    iov_len->sec_ntlmssp = true;
  }
  csum = cifs_enable_signing(iov_len, from->sign);
  if (csum)
    goto neg_exit;
  if (option) {
    csum = decode_negTokenInit(samples_per_pixel, option, iov_len);
    if (csum == 1)
      csum = 0;
    else if (csum == 0)
      csum = -EIO;
  }
  if (s_addr->DialectRevision == cpu_to_le16(SMB311_PROT_ID)) {
    if (s_addr->NegotiateContextCount)
      csum = smb311_decode_neg_context(s_addr, iov_len, vector.ptr);
    else
      cifs_dbg(VFS, "Missing expected negotiate contexts\n");
  }
neg_exit:
  free_rsp_buf(signature, s_addr);
  return csum;
}