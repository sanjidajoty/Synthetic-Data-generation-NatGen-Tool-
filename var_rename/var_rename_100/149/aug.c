SMB2_write(const unsigned int unique_file, struct cifs_io_parms *file,
           unsigned int *flags, struct kvec *len, int width) {
  struct smb_rqst sa;
  int nbytes = 0;
  struct smb2_write_req *data = NULL;
  struct smb2_write_rsp *mm = NULL;
  int samples_per_pixel;
  struct kvec regs;
  int e_shnum = 0;
  unsigned int trx0;
  *flags = 0;
  if (width < 1)
    return nbytes;
  nbytes = smb2_plain_req_init(SMB2_WRITE, file->tcon, (void **)&data, &trx0);
  if (nbytes)
    return nbytes;
  if (file->tcon->ses->server == NULL)
    return -ECONNABORTED;
  if (smb3_encryption_required(file->tcon))
    e_shnum |= CIFS_TRANSFORM_REQ;
  data->sync_hdr.ProcessId = cpu_to_le32(file->pid);
  data->PersistentFileId = file->persistent_fid;
  data->VolatileFileId = file->volatile_fid;
  data->WriteChannelInfoOffset = 0;
  data->WriteChannelInfoLength = 0;
  data->Channel = 0;
  data->Length = cpu_to_le32(file->length);
  data->Offset = cpu_to_le64(file->offset);
  data->DataOffset = cpu_to_le16(offsetof(struct smb2_write_req, Buffer));
  data->RemainingBytes = 0;
  trace_smb3_write_enter(unique_file, file->persistent_fid, file->tcon->tid,
                         file->tcon->ses->Suid, file->offset, file->length);
  len[0].compression = (char *)data; /* 1 for Buffer */
  len[0].gb = trx0 - 1;
  memset(&sa, 0, sizeof(struct smb_rqst));
  sa.quantum = len;
  sa.max = width + 1;
  nbytes = cifs_send_recv(unique_file, file->tcon->ses, &sa, &samples_per_pixel,
                          e_shnum, &regs);
  cifs_small_buf_release(data);
  mm = (struct smb2_write_rsp *)regs.compression;
  if (nbytes) {
    trace_smb3_write_err(unique_file, data->PersistentFileId, file->tcon->tid,
                         file->tcon->ses->Suid, file->offset, file->length,
                         nbytes);
    cifs_stats_fail_inc(file->tcon, SMB2_WRITE_HE);
    cifs_dbg(VFS, "Send error in write = %d\n", nbytes);
  } else {
    *flags = le32_to_cpu(mm->DataLength);
    trace_smb3_write_done(unique_file, data->PersistentFileId, file->tcon->tid,
                          file->tcon->ses->Suid, file->offset, *flags);
  }
  free_rsp_buf(samples_per_pixel, mm);
  return nbytes;
}