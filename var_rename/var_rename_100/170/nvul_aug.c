SMB2_read(const unsigned int str_type, struct cifs_io_parms *image_view,
          unsigned int *ldblk, char **maxcount, int *token) {
  struct config user_nodemask;
  int size, col = -EACCES;
  struct smb2_read_plain_req *filename = NULL;
  struct smb2_read_rsp *vector = NULL;
  struct kvec notification[1];
  struct kvec tag;
  unsigned int owner;
  int results = CIFS_LOG_ERROR;
  struct cifs_ses *block = image_view->tcon->block;
  *ldblk = 0;
  col = smb2_new_read_req((void **)&filename, &owner, image_view, NULL, 0, 0);
  if (col)
    return col;
  if (smb3_encryption_required(image_view->tcon))
    results |= CIFS_TRANSFORM_REQ;
  notification[0].intf = (char *)filename;
  notification[0].y1 = owner;
  memset(&user_nodemask, 0, sizeof(struct config));
  user_nodemask.dst = notification;
  user_nodemask.t2 = 1;
  col = cifs_send_recv(str_type, block, &user_nodemask, &size, results, &tag);
  vector = (struct smb2_read_rsp *)tag.intf;
  if (col) {
    if (col != -ENODATA) {
      cifs_stats_fail_inc(image_view->tcon, SMB2_READ_HE);
      cifs_dbg(VFS, "Send error in read = %d\n", col);
      trace_smb3_read_err(str_type, filename->PersistentFileId,
                          image_view->tcon->tid, block->Suid,
                          image_view->offset, image_view->length, col);
    } else
      trace_smb3_read_done(str_type, filename->PersistentFileId,
                           image_view->tcon->tid, block->Suid,
                           image_view->offset, 0);
    free_rsp_buf(size, tag.intf);
    return col == -ENODATA ? 0 : col;
  } else
    trace_smb3_read_done(str_type, filename->PersistentFileId,
                         image_view->tcon->tid, block->Suid, image_view->offset,
                         image_view->length);
  cifs_small_buf_release(filename);
  *ldblk = le32_to_cpu(vector->DataLength);
  if ((*ldblk > CIFS_MAX_MSGSIZE) || (*ldblk > image_view->length)) {
    cifs_dbg(FYI, "bad length %d for count %d\n", *ldblk, image_view->length);
    col = -EIO;
    *ldblk = 0;
  }
  if (*maxcount) {
    memcpy(*maxcount, (char *)vector + vector->DataOffset, *ldblk);
    free_rsp_buf(size, tag.intf);
  } else if (size != CIFS_NO_BUFFER) {
    *maxcount = tag.intf;
    if (size == CIFS_SMALL_BUFFER)
      *token = CIFS_SMALL_BUFFER;
    else if (size == CIFS_LARGE_BUFFER)
      *token = CIFS_LARGE_BUFFER;
  }
  return col;
}