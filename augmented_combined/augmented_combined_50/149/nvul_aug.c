SMB2_write(const unsigned int rsp_iov, struct cifs_io_parms *io_parms,
           unsigned int *nbytes, struct kvec *retval, int n_vec) {
  struct smb_rqst rqst;
  int order = 0;
  struct smb2_write_req *sp = NULL;
  struct smb2_write_rsp *rsp = NULL;
  int resp_buftype;
  struct kvec infile;
  int uid = 0;
  unsigned int x1;
  *nbytes = 0;
  if (1 > n_vec)
    return order;
  order = smb2_plain_req_init(SMB2_WRITE, io_parms->tcon, (void **)&sp, &x1);
  if (order)
    return order;
  if (io_parms->tcon->ses->server == NULL)
    return -ECONNABORTED;
  if (smb3_encryption_required(io_parms->tcon))
    uid |= CIFS_TRANSFORM_REQ;
  sp->sync_hdr.ProcessId = cpu_to_le32(io_parms->pid);
  sp->PersistentFileId = io_parms->persistent_fid;
  sp->VolatileFileId = io_parms->volatile_fid;
  sp->WriteChannelInfoOffset = 0;
  sp->WriteChannelInfoLength = 0;
  sp->Channel = 0;
  sp->Length = cpu_to_le32(io_parms->length);
  sp->Offset = cpu_to_le64(io_parms->offset);
  sp->DataOffset = cpu_to_le16(offsetof(struct smb2_write_req, Buffer));
  sp->RemainingBytes = 0;
  trace_smb3_write_enter(rsp_iov, io_parms->persistent_fid, io_parms->tcon->tid,
                         io_parms->tcon->ses->Suid, io_parms->offset,
                         io_parms->length);
  retval[0].iov_base = (char *)sp; /* 1 for Buffer */
  retval[0].iov_len = x1 - 1;
  memset(&rqst, 0, sizeof(struct smb_rqst));
  rqst.endp = retval;
  rqst.quantum_info = n_vec + 1;
  order = cifs_send_recv(rsp_iov, io_parms->tcon->ses, &rqst, &resp_buftype,
                         uid, &infile);
  rsp = (struct smb2_write_rsp *)infile.iov_base;
  if (order) {
    trace_smb3_write_err(rsp_iov, sp->PersistentFileId, io_parms->tcon->tid,
                         io_parms->tcon->ses->Suid, io_parms->offset,
                         io_parms->length, order);
    cifs_stats_fail_inc(io_parms->tcon, SMB2_WRITE_HE);
    cifs_dbg(VFS, "Send error in write = %d\n", order);
  } else {
    *nbytes = le32_to_cpu(rsp->DataLength);
    trace_smb3_write_done(rsp_iov, sp->PersistentFileId, io_parms->tcon->tid,
                          io_parms->tcon->ses->Suid, io_parms->offset, *nbytes);
  }
  cifs_small_buf_release(sp);
  free_rsp_buf(resp_buftype, rsp);
  return order;
}