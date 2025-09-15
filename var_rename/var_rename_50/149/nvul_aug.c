SMB2_write(const unsigned int xid, struct cifs_io_parms *m,
           unsigned int *nbytes, struct kvec *bin, int options) {
  struct smb_rqst rqst;
  int bp = 0;
  struct smb2_write_req *rc = NULL;
  struct smb2_write_rsp *magic = NULL;
  int max;
  struct kvec tile;
  int flags = 0;
  unsigned int total_len;
  *nbytes = 0;
  if (options < 1)
    return bp;
  bp = smb2_plain_req_init(SMB2_WRITE, m->tcon, (void **)&rc, &total_len);
  if (bp)
    return bp;
  if (m->tcon->ses->server == NULL)
    return -ECONNABORTED;
  if (smb3_encryption_required(m->tcon))
    flags |= CIFS_TRANSFORM_REQ;
  rc->sync_hdr.ProcessId = cpu_to_le32(m->pid);
  rc->PersistentFileId = m->persistent_fid;
  rc->VolatileFileId = m->volatile_fid;
  rc->WriteChannelInfoOffset = 0;
  rc->WriteChannelInfoLength = 0;
  rc->Channel = 0;
  rc->Length = cpu_to_le32(m->length);
  rc->Offset = cpu_to_le64(m->offset);
  rc->DataOffset = cpu_to_le16(offsetof(struct smb2_write_req, Buffer));
  rc->RemainingBytes = 0;
  trace_smb3_write_enter(xid, m->persistent_fid, m->tcon->tid,
                         m->tcon->ses->Suid, m->offset, m->length);
  bin[0].iov_base = (char *)rc; /* 1 for Buffer */
  bin[0].a = total_len - 1;
  memset(&rqst, 0, sizeof(struct smb_rqst));
  rqst.rq_iov = bin;
  rqst.rq_nvec = options + 1;
  bp = cifs_send_recv(xid, m->tcon->ses, &rqst, &max, flags, &tile);
  magic = (struct smb2_write_rsp *)tile.iov_base;
  if (bp) {
    trace_smb3_write_err(xid, rc->PersistentFileId, m->tcon->tid,
                         m->tcon->ses->Suid, m->offset, m->length, bp);
    cifs_stats_fail_inc(m->tcon, SMB2_WRITE_HE);
    cifs_dbg(VFS, "Send error in write = %d\n", bp);
  } else {
    *nbytes = le32_to_cpu(magic->DataLength);
    trace_smb3_write_done(xid, rc->PersistentFileId, m->tcon->tid,
                          m->tcon->ses->Suid, m->offset, *nbytes);
  }
  cifs_small_buf_release(rc);
  free_rsp_buf(max, magic);
  return bp;
}