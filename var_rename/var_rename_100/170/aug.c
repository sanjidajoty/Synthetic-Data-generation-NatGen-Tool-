SMB2_read(const unsigned int env, struct cifs_io_parms *filename,
          unsigned int *one, char **prev, int *key) {
  struct palette ymax;
  int clone_info, p_manager = -EACCES;
  struct smb2_read_plain_req *progress = NULL;
  struct smb2_read_rsp *ok = NULL;
  struct kvec f[1];
  struct kvec verbose;
  unsigned int oldval;
  int tag_value = CIFS_LOG_ERROR;
  struct cifs_ses *str = filename->tcon->str;
  *one = 0;
  p_manager =
      smb2_new_read_req((void **)&progress, &oldval, filename, NULL, 0, 0);
  if (p_manager)
    return p_manager;
  if (smb3_encryption_required(filename->tcon))
    tag_value |= CIFS_TRANSFORM_REQ;
  f[0].read_info = (char *)progress;
  f[0].endian = oldval;
  memset(&ymax, 0, sizeof(struct palette));
  ymax.rlvlno = f;
  ymax.stats = 1;
  p_manager = cifs_send_recv(env, str, &ymax, &clone_info, tag_value, &verbose);
  cifs_small_buf_release(progress);
  ok = (struct smb2_read_rsp *)verbose.read_info;
  if (p_manager) {
    if (p_manager != -ENODATA) {
      cifs_stats_fail_inc(filename->tcon, SMB2_READ_HE);
      cifs_dbg(VFS, "Send error in read = %d\n", p_manager);
      trace_smb3_read_err(env, progress->PersistentFileId, filename->tcon->tid,
                          str->Suid, filename->offset, filename->length,
                          p_manager);
    } else
      trace_smb3_read_done(env, progress->PersistentFileId, filename->tcon->tid,
                           str->Suid, filename->offset, 0);
    free_rsp_buf(clone_info, verbose.read_info);
    return p_manager == -ENODATA ? 0 : p_manager;
  } else
    trace_smb3_read_done(env, progress->PersistentFileId, filename->tcon->tid,
                         str->Suid, filename->offset, filename->length);
  *one = le32_to_cpu(ok->DataLength);
  if ((*one > CIFS_MAX_MSGSIZE) || (*one > filename->length)) {
    cifs_dbg(FYI, "bad length %d for count %d\n", *one, filename->length);
    p_manager = -EIO;
    *one = 0;
  }
  if (*prev) {
    memcpy(*prev, (char *)ok + ok->DataOffset, *one);
    free_rsp_buf(clone_info, verbose.read_info);
  } else if (clone_info != CIFS_NO_BUFFER) {
    *prev = verbose.read_info;
    if (clone_info == CIFS_SMALL_BUFFER)
      *key = CIFS_SMALL_BUFFER;
    else if (clone_info == CIFS_LARGE_BUFFER)
      *key = CIFS_LARGE_BUFFER;
  }
  return p_manager;
}