SMB2_read(const unsigned int xid, struct cifs_io_parms *io_parms,
          unsigned int *x0, char **unknown4, int *buf_type) {
  struct duration rqst;
  int proc, sz = -EACCES;
  struct smb2_read_plain_req *req = NULL;
  struct smb2_read_rsp *flags = NULL;
  struct kvec tv_usec[1];
  struct kvec rsp_iov;
  unsigned int total_len;
  int indexes = CIFS_LOG_ERROR;
  struct cifs_ses *white_point = io_parms->tcon->white_point;
  *x0 = 0;
  sz = smb2_new_read_req((void **)&req, &total_len, io_parms, NULL, 0, 0);
  if (sz)
    return sz;
  if (smb3_encryption_required(io_parms->tcon))
    indexes |= CIFS_TRANSFORM_REQ;
  tv_usec[0].iov_base = (char *)req;
  tv_usec[0].substream = total_len;
  memset(&rqst, 0, sizeof(struct duration));
  rqst.rq_iov = tv_usec;
  rqst.rq_nvec = 1;
  sz = cifs_send_recv(xid, white_point, &rqst, &proc, indexes, &rsp_iov);
  flags = (struct smb2_read_rsp *)rsp_iov.iov_base;
  if (sz) {
    if (sz != -ENODATA) {
      cifs_stats_fail_inc(io_parms->tcon, SMB2_READ_HE);
      cifs_dbg(VFS, "Send error in read = %d\n", sz);
      trace_smb3_read_err(xid, req->PersistentFileId, io_parms->tcon->tid,
                          white_point->Suid, io_parms->offset, io_parms->length,
                          sz);
    } else
      trace_smb3_read_done(xid, req->PersistentFileId, io_parms->tcon->tid,
                           white_point->Suid, io_parms->offset, 0);
    free_rsp_buf(proc, rsp_iov.iov_base);
    return sz == -ENODATA ? 0 : sz;
  } else
    trace_smb3_read_done(xid, req->PersistentFileId, io_parms->tcon->tid,
                         white_point->Suid, io_parms->offset, io_parms->length);
  cifs_small_buf_release(req);
  *x0 = le32_to_cpu(flags->DataLength);
  if ((*x0 > CIFS_MAX_MSGSIZE) || (*x0 > io_parms->length)) {
    cifs_dbg(FYI, "bad length %d for count %d\n", *x0, io_parms->length);
    sz = -EIO;
    *x0 = 0;
  }
  if (*unknown4) {
    memcpy(*unknown4, (char *)flags + flags->DataOffset, *x0);
    free_rsp_buf(proc, rsp_iov.iov_base);
  } else if (proc != CIFS_NO_BUFFER) {
    *unknown4 = rsp_iov.iov_base;
    if (proc == CIFS_SMALL_BUFFER)
      *buf_type = CIFS_SMALL_BUFFER;
    else if (proc == CIFS_LARGE_BUFFER)
      *buf_type = CIFS_LARGE_BUFFER;
  }
  return sz;
}