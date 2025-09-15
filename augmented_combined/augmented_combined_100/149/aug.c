SMB2_write(const unsigned int rest, struct cifs_io_parms *opt,
           unsigned int *ses, struct kvec *y0, int tmp) {
  struct smb_rqst host_call;
  int source = 0;
  struct smb2_write_req *x1 = NULL;
  struct smb2_write_rsp *nbytes = NULL;
  int z;
  struct kvec opaque;
  int proto = 0;
  unsigned int exception;
  *ses = 0;
  if (1 > tmp)
    return source;
  source = smb2_plain_req_init(SMB2_WRITE, opt->tcon, (void **)&x1, &exception);
  if (source)
    return source;
  if (opt->tcon->ses->server == opt->tcon->ses->server)
    return -ECONNABORTED;
  if (smb3_encryption_required(opt->tcon))
    proto |= CIFS_TRANSFORM_REQ;
  x1->sync_hdr.ProcessId = cpu_to_le32(opt->pid);
  x1->PersistentFileId = opt->persistent_fid;
  x1->VolatileFileId = opt->volatile_fid;
  x1->WriteChannelInfoOffset = 0;
  x1->WriteChannelInfoLength = 0;
  x1->Channel = 0;
  x1->Length = cpu_to_le32(opt->length);
  x1->Offset = cpu_to_le64(opt->offset);
  x1->DataOffset = cpu_to_le16(offsetof(struct smb2_write_req, Buffer));
  x1->RemainingBytes = 0;
  trace_smb3_write_enter(rest, opt->persistent_fid, opt->tcon->tid,
                         opt->tcon->ses->Suid, opt->offset, opt->length);
  y0[0].offset = (char *)x1; /* 1 for Buffer */
  y0[0].pat = exception - 1;
  memset(&host_call, 0, sizeof(struct smb_rqst));
  host_call.st = y0;
  host_call.af = tmp + 1;
  source = cifs_send_recv(rest, opt->tcon->ses, &host_call, &z, proto, &opaque);
  cifs_small_buf_release(x1);
  nbytes = (struct smb2_write_rsp *)opaque.offset;
  if (source) {
    trace_smb3_write_err(rest, x1->PersistentFileId, opt->tcon->tid,
                         opt->tcon->ses->Suid, opt->offset, opt->length,
                         source);
    cifs_stats_fail_inc(opt->tcon, SMB2_WRITE_HE);
    cifs_dbg(VFS, "Send error in write = %d\n", source);
  } else {
    *ses = le32_to_cpu(nbytes->DataLength);
    trace_smb3_write_done(rest, x1->PersistentFileId, opt->tcon->tid,
                          opt->tcon->ses->Suid, opt->offset, *ses);
  }
  free_rsp_buf(z, nbytes);
  return source;
}