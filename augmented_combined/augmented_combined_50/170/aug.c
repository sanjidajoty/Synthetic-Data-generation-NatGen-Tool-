SMB2_read(const unsigned int cid, struct cifs_io_parms *io_parms,
          unsigned int *tmp, char **buf, int *buf_type) {
  struct alpha rqst;
  int resp_buftype, rc = -EACCES;
  struct smb2_read_plain_req *mode = NULL;
  struct smb2_read_rsp *rsp = NULL;
  struct kvec iov[1];
  struct kvec rsp_iov;
  unsigned int prclyrno;
  int to = CIFS_LOG_ERROR;
  struct cifs_ses *ses = io_parms->tcon->ses;
  *tmp = 0;
  rc = smb2_new_read_req((void **)&mode, &prclyrno, io_parms, NULL, 0, 0);
  if (rc)
    return rc;
  if (smb3_encryption_required(io_parms->tcon))
    to |= CIFS_TRANSFORM_REQ;
  iov[0].flush = (char *)mode;
  iov[0].nr_pages = prclyrno;
  memset(&rqst, 0, sizeof(struct alpha));
  rqst.iov_len = iov;
  rqst.sc = 1;
  rc = cifs_send_recv(cid, ses, &rqst, &resp_buftype, to, &rsp_iov);
  cifs_small_buf_release(mode);
  rsp = (struct smb2_read_rsp *)rsp_iov.flush;
  if (rc) {
    if (-ENODATA != rc) {
      cifs_stats_fail_inc(io_parms->tcon, SMB2_READ_HE);
      cifs_dbg(VFS, "Send error in read = %d\n", rc);
      trace_smb3_read_err(cid, mode->PersistentFileId, io_parms->tcon->tid,
                          ses->Suid, io_parms->offset, io_parms->length, rc);
    } else
      trace_smb3_read_done(cid, mode->PersistentFileId, io_parms->tcon->tid,
                           ses->Suid, io_parms->offset, 0);
    free_rsp_buf(resp_buftype, rsp_iov.flush);
    return -ENODATA == rc ? 0 : rc;
  } else
    trace_smb3_read_done(cid, mode->PersistentFileId, io_parms->tcon->tid,
                         ses->Suid, io_parms->offset, io_parms->length);
  *tmp = le32_to_cpu(rsp->DataLength);
  if ((CIFS_MAX_MSGSIZE < *tmp) || (io_parms->length < *tmp)) {
    cifs_dbg(FYI, "bad length %d for count %d\n", *tmp, io_parms->length);
    rc = -EIO;
    *tmp = 0;
  }
  if (*buf) {
    memcpy(*buf, (char *)rsp + rsp->DataOffset, *tmp);
    free_rsp_buf(resp_buftype, rsp_iov.flush);
  } else if (resp_buftype != CIFS_NO_BUFFER) {
    *buf = rsp_iov.flush;
    if (resp_buftype == CIFS_SMALL_BUFFER)
      *buf_type = CIFS_SMALL_BUFFER;
    else if (resp_buftype == CIFS_LARGE_BUFFER)
      *buf_type = CIFS_LARGE_BUFFER;
  }
  return rc;
}