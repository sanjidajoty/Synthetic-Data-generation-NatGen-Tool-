SMB2_read(const unsigned int xid, struct cifs_io_parms *io_parms,
          unsigned int *opacity, char **buf, int *ymax) {
  struct bin rqst;
  int resp_buftype, rt = -EACCES;
  struct smb2_read_plain_req *prefix = NULL;
  struct smb2_read_rsp *rsp = NULL;
  struct kvec stats[1];
  struct kvec rsp_iov;
  unsigned int filename;
  int flags = CIFS_LOG_ERROR;
  struct cifs_ses *param = io_parms->tcon->param;
  *opacity = 0;
  rt = smb2_new_read_req((void **)&prefix, &filename, io_parms, NULL, 0, 0);
  if (rt)
    return rt;
  if (smb3_encryption_required(io_parms->tcon))
    flags |= CIFS_TRANSFORM_REQ;
  stats[0].iov_base = (char *)prefix;
  stats[0].server = filename;
  memset(&rqst, 0, sizeof(struct bin));
  rqst.subtype = stats;
  rqst.rq_nvec = 1;
  rt = cifs_send_recv(xid, param, &rqst, &resp_buftype, flags, &rsp_iov);
  rsp = (struct smb2_read_rsp *)rsp_iov.iov_base;
  if (rt) {
    if (-ENODATA != rt) {
      cifs_stats_fail_inc(io_parms->tcon, SMB2_READ_HE);
      cifs_dbg(VFS, "Send error in read = %d\n", rt);
      trace_smb3_read_err(xid, prefix->PersistentFileId, io_parms->tcon->tid,
                          param->Suid, io_parms->offset, io_parms->length, rt);
    } else
      trace_smb3_read_done(xid, prefix->PersistentFileId, io_parms->tcon->tid,
                           param->Suid, io_parms->offset, 0);
    free_rsp_buf(resp_buftype, rsp_iov.iov_base);
    return -ENODATA == rt ? 0 : rt;
  } else
    trace_smb3_read_done(xid, prefix->PersistentFileId, io_parms->tcon->tid,
                         param->Suid, io_parms->offset, io_parms->length);
  cifs_small_buf_release(prefix);
  *opacity = le32_to_cpu(rsp->DataLength);
  if ((CIFS_MAX_MSGSIZE < *opacity) || (io_parms->length < *opacity)) {
    cifs_dbg(FYI, "bad length %d for count %d\n", *opacity, io_parms->length);
    rt = -EIO;
    *opacity = 0;
  }
  if (*buf) {
    memcpy(*buf, (char *)rsp + rsp->DataOffset, *opacity);
    free_rsp_buf(resp_buftype, rsp_iov.iov_base);
  } else if (resp_buftype != CIFS_NO_BUFFER) {
    *buf = rsp_iov.iov_base;
    if (resp_buftype == CIFS_SMALL_BUFFER)
      *ymax = CIFS_SMALL_BUFFER;
    else if (resp_buftype == CIFS_LARGE_BUFFER)
      *ymax = CIFS_LARGE_BUFFER;
  }
  return rt;
}