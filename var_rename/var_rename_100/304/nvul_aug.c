SMB2_negotiate(const unsigned int version_number, struct cifs_ses *link_shdr) {
  struct smb_rqst type;
  struct smb2_negotiate_req *m;
  struct smb2_negotiate_rsp *pp;
  struct kvec ts[1];
  struct kvec opacity;
  int compact_pixels = 0;
  int source;
  struct TCP_Server_Info *pc = link_shdr->pc;
  int range, sin_family;
  char *mng_info;
  int entries = CIFS_NEG_OP;
  unsigned int dev;
  cifs_dbg(FYI, "Negotiate protocol\n");
  if (!pc) {
    WARN(1, "%s: server is NULL!\n", __func__);
    return -EIO;
  }
  compact_pixels = smb2_plain_req_init(SMB2_NEGOTIATE, NULL, (void **)&m, &dev);
  if (compact_pixels)
    return compact_pixels;
  m->sync_hdr.SessionId = 0;
  memset(pc->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  memset(link_shdr->preauth_sha_hash, 0, SMB2_PREAUTH_HASH_SIZE);
  if (strcmp(link_shdr->pc->vals->version_string, SMB3ANY_VERSION_STRING) ==
      0) {
    m->Dialects[0] = cpu_to_le16(SMB30_PROT_ID);
    m->Dialects[1] = cpu_to_le16(SMB302_PROT_ID);
    m->DialectCount = cpu_to_le16(2);
    dev += 4;
  } else if (strcmp(link_shdr->pc->vals->version_string,
                    SMBDEFAULT_VERSION_STRING) == 0) {
    m->Dialects[0] = cpu_to_le16(SMB21_PROT_ID);
    m->Dialects[1] = cpu_to_le16(SMB30_PROT_ID);
    m->Dialects[2] = cpu_to_le16(SMB302_PROT_ID);
    m->Dialects[3] = cpu_to_le16(SMB311_PROT_ID);
    m->DialectCount = cpu_to_le16(4);
    dev += 8;
  } else { /* otherwise send specific dialect */
    m->Dialects[0] = cpu_to_le16(link_shdr->pc->vals->protocol_id);
    m->DialectCount = cpu_to_le16(1);
    dev += 2;
  } /* only one of SMB2 signing flags may be set in SMB2 request */
  if (link_shdr->sign)
    m->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_REQUIRED);
  else if (z & CIFSSEC_MAY_SIGN)
    m->SecurityMode = cpu_to_le16(SMB2_NEGOTIATE_SIGNING_ENABLED);
  else
    m->SecurityMode = 0;
  m->Capabilities = cpu_to_le32(
      link_shdr->pc->vals
          ->req_capabilities); /* ClientGUID must be zero for SMB2.02 dialect */
  if (link_shdr->pc->vals->protocol_id == SMB20_PROT_ID)
    memset(m->ClientGUID, 0, SMB2_CLIENT_GUID_SIZE);
  else {
    memcpy(m->ClientGUID, pc->client_guid, SMB2_CLIENT_GUID_SIZE);
    if ((link_shdr->pc->vals->protocol_id == SMB311_PROT_ID) ||
        (strcmp(link_shdr->pc->vals->version_string,
                SMBDEFAULT_VERSION_STRING) == 0))
      assemble_neg_contexts(m, &dev);
  }
  ts[0].af = (char *)m;
  ts[0].num = dev;
  memset(&type, 0, sizeof(struct smb_rqst));
  type.indexes = ts;
  type.name_len = 1;
  compact_pixels = cifs_send_recv(version_number, link_shdr, &type, &source,
                                  entries, &opacity);
  cifs_small_buf_release(m);
  pp =
      (struct smb2_negotiate_rsp *)opacity
          .af; /*
                * No tcon so can't do
                * cifs_stats_inc(&tcon->stats.smb2_stats.smb2_com_fail[SMB2...]);
                */
  if (compact_pixels == -EOPNOTSUPP) {
    cifs_dbg(VFS, "Dialect not supported by server. Consider "
                  "specifying vers=1.0 or vers=2.0 on mount for accessing"
                  " older servers\n");
    goto neg_exit;
  } else if (compact_pixels != 0)
    goto neg_exit;
  if (strcmp(link_shdr->pc->vals->version_string, SMB3ANY_VERSION_STRING) ==
      0) {
    if (pp->DialectRevision == cpu_to_le16(SMB20_PROT_ID)) {
      cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
      return -EIO;
    } else if (pp->DialectRevision == cpu_to_le16(SMB21_PROT_ID)) {
      cifs_dbg(VFS, "SMB2.1 dialect returned but not requested\n");
      return -EIO;
    }
  } else if (strcmp(link_shdr->pc->vals->version_string,
                    SMBDEFAULT_VERSION_STRING) == 0) {
    if (pp->DialectRevision == cpu_to_le16(SMB20_PROT_ID)) {
      cifs_dbg(VFS, "SMB2 dialect returned but not requested\n");
      return -EIO;
    } else if (pp->DialectRevision ==
               cpu_to_le16(SMB21_PROT_ID)) { /* ops set to 3.0 by default for
                                                default so update */
      link_shdr->pc->ops = &endian;
      link_shdr->pc->vals = &pi;
    } else if (pp->DialectRevision == cpu_to_le16(SMB311_PROT_ID)) {
      link_shdr->pc->ops = &p;
      link_shdr->pc->vals = &stack;
    }
  } else if (le16_to_cpu(pp->DialectRevision) !=
             link_shdr->pc->vals
                 ->protocol_id) { /* if requested single dialect ensure returned
                                     dialect matched */
    cifs_dbg(VFS, "Illegal 0x%x dialect returned: not requested\n",
             le16_to_cpu(pp->DialectRevision));
    return -EIO;
  }
  cifs_dbg(FYI, "mode 0x%x\n", pp->SecurityMode);
  if (pp->DialectRevision == cpu_to_le16(SMB20_PROT_ID))
    cifs_dbg(FYI, "negotiated smb2.0 dialect\n");
  else if (pp->DialectRevision == cpu_to_le16(SMB21_PROT_ID))
    cifs_dbg(FYI, "negotiated smb2.1 dialect\n");
  else if (pp->DialectRevision == cpu_to_le16(SMB30_PROT_ID))
    cifs_dbg(FYI, "negotiated smb3.0 dialect\n");
  else if (pp->DialectRevision == cpu_to_le16(SMB302_PROT_ID))
    cifs_dbg(FYI, "negotiated smb3.02 dialect\n");
  else if (pp->DialectRevision == cpu_to_le16(SMB311_PROT_ID))
    cifs_dbg(FYI, "negotiated smb3.1.1 dialect\n");
  else {
    cifs_dbg(VFS, "Illegal dialect returned by server 0x%x\n",
             le16_to_cpu(pp->DialectRevision));
    compact_pixels = -EIO;
    goto neg_exit;
  }
  pc->dialect = le16_to_cpu(
      pp->DialectRevision); /*
                             * Keep a copy of the hash after negprot. This hash
                             * will be the starting hash value for all sessions
                             * made from this server.
                             */
  memcpy(pc->preauth_sha_hash, link_shdr->preauth_sha_hash,
         SMB2_PREAUTH_HASH_SIZE); /* SMB2 only has an extended negflavor */
  pc->negflavor = CIFS_NEGFLAVOR_EXTENDED; /* set it to the maximum buffer size
                                              value we can send with 1 credit */
  pc->maxBuf = min_t(unsigned int, le32_to_cpu(pp->MaxTransactSize),
                     SMB2_MAX_BUFFER_SIZE);
  pc->max_read = le32_to_cpu(pp->MaxReadSize);
  pc->max_write = le32_to_cpu(pp->MaxWriteSize);
  pc->sec_mode = le16_to_cpu(pp->SecurityMode);
  if ((pc->sec_mode & SMB2_SEC_MODE_FLAGS_ALL) != pc->sec_mode)
    cifs_dbg(FYI, "Server returned unexpected security mode 0x%x\n",
             pc->sec_mode);
  pc->capabilities = le32_to_cpu(pp->Capabilities); /* Internal types */
  pc->capabilities |= SMB2_NT_FIND | SMB2_LARGE_FILES;
  mng_info = smb2_get_data_area_len(
      &range, &sin_family,
      (struct smb2_sync_hdr *)
          pp); /*
                * See MS-SMB2 section 2.2.4: if no blob, client picks default
                *which for us will be ses->sectype = RawNTLMSSP; but for time
                *being this is our only auth choice so doesn't matter. We just
                *found a server which sets blob length to zero expecting raw.
                */
  if (sin_family == 0) {
    cifs_dbg(FYI, "missing security blob on negprot\n");
    pc->sec_ntlmssp = true;
  }
  compact_pixels = cifs_enable_signing(pc, link_shdr->sign);
  if (compact_pixels)
    goto neg_exit;
  if (sin_family) {
    compact_pixels = decode_negTokenInit(mng_info, sin_family, pc);
    if (compact_pixels == 1)
      compact_pixels = 0;
    else if (compact_pixels == 0)
      compact_pixels = -EIO;
  }
  if (pp->DialectRevision == cpu_to_le16(SMB311_PROT_ID)) {
    if (pp->NegotiateContextCount)
      compact_pixels = smb311_decode_neg_context(pp, pc, opacity.num);
    else
      cifs_dbg(VFS, "Missing expected negotiate contexts\n");
  }
neg_exit:
  free_rsp_buf(source, pp);
  return compact_pixels;
}