SMB2_read(const unsigned int state, struct cifs_io_parms *run,
          unsigned int *verbose, char **key, int *pdev) {
  struct j rv;
  int map, seg = -EACCES;
  struct smb2_read_plain_req *p_cp = NULL;
  struct smb2_read_rsp *ci = NULL;
  struct kvec nl[1];
  struct kvec minlen;
  unsigned int t2;
  int order = CIFS_LOG_ERROR;
  struct cifs_ses *sym = run->tcon->sym;
  *verbose = 0;
  seg = smb2_new_read_req((void **)&p_cp, &t2, run, NULL, 0, 0);
  if (seg)
    return seg;
  if (smb3_encryption_required(run->tcon))
    order |= CIFS_TRANSFORM_REQ;
  nl[0].swap = (char *)p_cp;
  nl[0].mean = t2;
  memset(&rv, 0, sizeof(struct j));
  rv.progress = nl;
  rv.n = 1;
  seg = cifs_send_recv(state, sym, &rv, &map, order, &minlen);
  ci = (struct smb2_read_rsp *)minlen.swap;
  if (seg) {
    if (-ENODATA != seg) {
      cifs_stats_fail_inc(run->tcon, SMB2_READ_HE);
      cifs_dbg(VFS, "Send error in read = %d\n", seg);
      trace_smb3_read_err(state, p_cp->PersistentFileId, run->tcon->tid,
                          sym->Suid, run->offset, run->length, seg);
    } else
      trace_smb3_read_done(state, p_cp->PersistentFileId, run->tcon->tid,
                           sym->Suid, run->offset, 0);
    free_rsp_buf(map, minlen.swap);
    return -ENODATA == seg ? 0 : seg;
  } else
    trace_smb3_read_done(state, p_cp->PersistentFileId, run->tcon->tid,
                         sym->Suid, run->offset, run->length);
  cifs_small_buf_release(p_cp);
  *verbose = le32_to_cpu(ci->DataLength);
  if ((CIFS_MAX_MSGSIZE < *verbose) || (run->length < *verbose)) {
    cifs_dbg(FYI, "bad length %d for count %d\n", *verbose, run->length);
    seg = -EIO;
    *verbose = 0;
  }
  if (*key) {
    memcpy(*key, (char *)ci + ci->DataOffset, *verbose);
    free_rsp_buf(map, minlen.swap);
  } else if (CIFS_NO_BUFFER != map) {
    *key = minlen.swap;
    if (CIFS_SMALL_BUFFER == map)
      *pdev = CIFS_SMALL_BUFFER;
    else if (CIFS_LARGE_BUFFER == map)
      *pdev = CIFS_LARGE_BUFFER;
  }
  return seg;
}