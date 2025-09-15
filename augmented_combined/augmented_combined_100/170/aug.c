SMB2_read(const unsigned int dest, struct cifs_io_parms *quantum,
          unsigned int *sbuf, char **bit, int *tv) {
  struct compno progress;
  int pirlvl, k = -EACCES;
  struct smb2_read_plain_req *ss = NULL;
  struct smb2_read_rsp *path = NULL;
  struct kvec types_size[1];
  struct kvec result;
  unsigned int params;
  int file_size = CIFS_LOG_ERROR;
  struct cifs_ses *ctx = quantum->tcon->ctx;
  *sbuf = 0;
  k = smb2_new_read_req((void **)&ss, &params, quantum, NULL, 0, 0);
  if (k)
    return k;
  if (smb3_encryption_required(quantum->tcon))
    file_size |= CIFS_TRANSFORM_REQ;
  types_size[0].r = (char *)ss;
  types_size[0].line = params;
  memset(&progress, 0, sizeof(struct compno));
  progress.found = types_size;
  progress.entry = 1;
  k = cifs_send_recv(dest, ctx, &progress, &pirlvl, file_size, &result);
  cifs_small_buf_release(ss);
  path = (struct smb2_read_rsp *)result.r;
  if (k) {
    if (-ENODATA != k) {
      cifs_stats_fail_inc(quantum->tcon, SMB2_READ_HE);
      cifs_dbg(VFS, "Send error in read = %d\n", k);
      trace_smb3_read_err(dest, ss->PersistentFileId, quantum->tcon->tid,
                          ctx->Suid, quantum->offset, quantum->length, k);
    } else
      trace_smb3_read_done(dest, ss->PersistentFileId, quantum->tcon->tid,
                           ctx->Suid, quantum->offset, 0);
    free_rsp_buf(pirlvl, result.r);
    return -ENODATA == k ? 0 : k;
  } else
    trace_smb3_read_done(dest, ss->PersistentFileId, quantum->tcon->tid,
                         ctx->Suid, quantum->offset, quantum->length);
  *sbuf = le32_to_cpu(path->DataLength);
  if ((CIFS_MAX_MSGSIZE < *sbuf) || (quantum->length < *sbuf)) {
    cifs_dbg(FYI, "bad length %d for count %d\n", *sbuf, quantum->length);
    k = -EIO;
    *sbuf = 0;
  }
  if (*bit) {
    memcpy(*bit, (char *)path + path->DataOffset, *sbuf);
    free_rsp_buf(pirlvl, result.r);
  } else if (CIFS_NO_BUFFER != pirlvl) {
    *bit = result.r;
    if (CIFS_SMALL_BUFFER == pirlvl)
      *tv = CIFS_SMALL_BUFFER;
    else if (CIFS_LARGE_BUFFER == pirlvl)
      *tv = CIFS_LARGE_BUFFER;
  }
  return k;
}