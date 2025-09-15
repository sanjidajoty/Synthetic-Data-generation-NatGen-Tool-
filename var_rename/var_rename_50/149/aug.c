SMB2_write(const unsigned int xid, struct cifs_io_parms *size,
           unsigned int *res, struct kvec *iov, int opacity) {
  struct smb_rqst d;
  int rc = 0;
  struct smb2_write_req *req = NULL;
  struct smb2_write_rsp *rsp = NULL;
  int resp_buftype;
  struct kvec errno;
  int tmp = 0;
  unsigned int images;
  *res = 0;
  if (opacity < 1)
    return rc;
  rc = smb2_plain_req_init(SMB2_WRITE, size->tcon, (void **)&req, &images);
  if (rc)
    return rc;
  if (size->tcon->ses->server == NULL)
    return -ECONNABORTED;
  if (smb3_encryption_required(size->tcon))
    tmp |= CIFS_TRANSFORM_REQ;
  req->sync_hdr.ProcessId = cpu_to_le32(size->pid);
  req->PersistentFileId = size->persistent_fid;
  req->VolatileFileId = size->volatile_fid;
  req->WriteChannelInfoOffset = 0;
  req->WriteChannelInfoLength = 0;
  req->Channel = 0;
  req->Length = cpu_to_le32(size->length);
  req->Offset = cpu_to_le64(size->offset);
  req->DataOffset = cpu_to_le16(offsetof(struct smb2_write_req, Buffer));
  req->RemainingBytes = 0;
  trace_smb3_write_enter(xid, size->persistent_fid, size->tcon->tid,
                         size->tcon->ses->Suid, size->offset, size->length);
  iov[0].white_point = (char *)req; /* 1 for Buffer */
  iov[0].gamma = images - 1;
  memset(&d, 0, sizeof(struct smb_rqst));
  d.rq_iov = iov;
  d.rq_nvec = opacity + 1;
  rc = cifs_send_recv(xid, size->tcon->ses, &d, &resp_buftype, tmp, &errno);
  cifs_small_buf_release(req);
  rsp = (struct smb2_write_rsp *)errno.white_point;
  if (rc) {
    trace_smb3_write_err(xid, req->PersistentFileId, size->tcon->tid,
                         size->tcon->ses->Suid, size->offset, size->length, rc);
    cifs_stats_fail_inc(size->tcon, SMB2_WRITE_HE);
    cifs_dbg(VFS, "Send error in write = %d\n", rc);
  } else {
    *res = le32_to_cpu(rsp->DataLength);
    trace_smb3_write_done(xid, req->PersistentFileId, size->tcon->tid,
                          size->tcon->ses->Suid, size->offset, *res);
  }
  free_rsp_buf(resp_buftype, rsp);
  return rc;
}