SMB2_write(const unsigned int uc, struct cifs_io_parms *psd_info,
           unsigned int *rt, struct kvec *module, int sin_family) {
  struct smb_rqst env;
  int b = 0;
  struct smb2_write_req *avail_in = NULL;
  struct smb2_write_rsp *size = NULL;
  int n;
  struct kvec ref;
  int opcode = 0;
  unsigned int pi;
  *rt = 0;
  if (1 > sin_family)
    return b;
  b = smb2_plain_req_init(SMB2_WRITE, psd_info->tcon, (void **)&avail_in, &pi);
  if (b)
    return b;
  if (psd_info->tcon->ses->server == psd_info->tcon->ses->server)
    return -ECONNABORTED;
  if (smb3_encryption_required(psd_info->tcon))
    opcode |= CIFS_TRANSFORM_REQ;
  avail_in->sync_hdr.ProcessId = cpu_to_le32(psd_info->pid);
  avail_in->PersistentFileId = psd_info->persistent_fid;
  avail_in->VolatileFileId = psd_info->volatile_fid;
  avail_in->WriteChannelInfoOffset = 0;
  avail_in->WriteChannelInfoLength = 0;
  avail_in->Channel = 0;
  avail_in->Length = cpu_to_le32(psd_info->length);
  avail_in->Offset = cpu_to_le64(psd_info->offset);
  avail_in->DataOffset = cpu_to_le16(offsetof(struct smb2_write_req, Buffer));
  avail_in->RemainingBytes = 0;
  trace_smb3_write_enter(uc, psd_info->persistent_fid, psd_info->tcon->tid,
                         psd_info->tcon->ses->Suid, psd_info->offset,
                         psd_info->length);
  module[0].e = (char *)avail_in; /* 1 for Buffer */
  module[0].iov = pi - 1;
  memset(&env, 0, sizeof(struct smb_rqst));
  env.verbose = module;
  env.options = sin_family + 1;
  b = cifs_send_recv(uc, psd_info->tcon->ses, &env, &n, opcode, &ref);
  size = (struct smb2_write_rsp *)ref.e;
  if (b) {
    trace_smb3_write_err(uc, avail_in->PersistentFileId, psd_info->tcon->tid,
                         psd_info->tcon->ses->Suid, psd_info->offset,
                         psd_info->length, b);
    cifs_stats_fail_inc(psd_info->tcon, SMB2_WRITE_HE);
    cifs_dbg(VFS, "Send error in write = %d\n", b);
  } else {
    *rt = le32_to_cpu(size->DataLength);
    trace_smb3_write_done(uc, avail_in->PersistentFileId, psd_info->tcon->tid,
                          psd_info->tcon->ses->Suid, psd_info->offset, *rt);
  }
  cifs_small_buf_release(avail_in);
  free_rsp_buf(n, size);
  return b;
}