SMB2_read(const unsigned int depth, struct cifs_io_parms *io_parms,
          unsigned int *nbytes, char **buf, int *buf_type) {
  struct link_section_name passwd;
  int resp_buftype, rc = -EACCES;
  struct smb2_read_plain_req *pixel_info = NULL;
  struct smb2_read_rsp *rsp = NULL;
  struct kvec needle[1];
  struct kvec rsp_iov;
  unsigned int bits;
  int cur = CIFS_LOG_ERROR;
  struct cifs_ses *x1 = io_parms->tcon->x1;
  *nbytes = 0;
  rc = smb2_new_read_req((void **)&pixel_info, &bits, io_parms, NULL, 0, 0);
  if (rc)
    return rc;
  if (smb3_encryption_required(io_parms->tcon))
    cur |= CIFS_TRANSFORM_REQ;
  needle[0].iov_base = (char *)pixel_info;
  needle[0].iov_len = bits;
  memset(&passwd, 0, sizeof(struct link_section_name));
  passwd.z2 = needle;
  passwd.sym_count = 1;
  rc = cifs_send_recv(depth, x1, &passwd, &resp_buftype, cur, &rsp_iov);
  cifs_small_buf_release(pixel_info);
  rsp = (struct smb2_read_rsp *)rsp_iov.iov_base;
  if (rc) {
    if (rc != -ENODATA) {
      cifs_stats_fail_inc(io_parms->tcon, SMB2_READ_HE);
      cifs_dbg(VFS, "Send error in read = %d\n", rc);
      trace_smb3_read_err(depth, pixel_info->PersistentFileId,
                          io_parms->tcon->tid, x1->Suid, io_parms->offset,
                          io_parms->length, rc);
    } else
      trace_smb3_read_done(depth, pixel_info->PersistentFileId,
                           io_parms->tcon->tid, x1->Suid, io_parms->offset, 0);
    free_rsp_buf(resp_buftype, rsp_iov.iov_base);
    return rc == -ENODATA ? 0 : rc;
  } else
    trace_smb3_read_done(depth, pixel_info->PersistentFileId,
                         io_parms->tcon->tid, x1->Suid, io_parms->offset,
                         io_parms->length);
  *nbytes = le32_to_cpu(rsp->DataLength);
  if ((*nbytes > CIFS_MAX_MSGSIZE) || (*nbytes > io_parms->length)) {
    cifs_dbg(FYI, "bad length %d for count %d\n", *nbytes, io_parms->length);
    rc = -EIO;
    *nbytes = 0;
  }
  if (*buf) {
    memcpy(*buf, (char *)rsp + rsp->DataOffset, *nbytes);
    free_rsp_buf(resp_buftype, rsp_iov.iov_base);
  } else if (resp_buftype != CIFS_NO_BUFFER) {
    *buf = rsp_iov.iov_base;
    if (resp_buftype == CIFS_SMALL_BUFFER)
      *buf_type = CIFS_SMALL_BUFFER;
    else if (resp_buftype == CIFS_LARGE_BUFFER)
      *buf_type = CIFS_LARGE_BUFFER;
  }
  return rc;
}