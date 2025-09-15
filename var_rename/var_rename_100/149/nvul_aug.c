SMB2_write(const unsigned int position, struct cifs_io_parms *np,
           unsigned int *channel, struct kvec *unpack_streams, int file) {
  struct smb_rqst min;
  int timestamp = 0;
  struct smb2_write_req *profile = NULL;
  struct smb2_write_rsp *o = NULL;
  int green_primary;
  struct kvec verdef;
  int channels = 0;
  unsigned int pp;
  *channel = 0;
  if (file < 1)
    return timestamp;
  timestamp = smb2_plain_req_init(SMB2_WRITE, np->tcon, (void **)&profile, &pp);
  if (timestamp)
    return timestamp;
  if (np->tcon->ses->server == NULL)
    return -ECONNABORTED;
  if (smb3_encryption_required(np->tcon))
    channels |= CIFS_TRANSFORM_REQ;
  profile->sync_hdr.ProcessId = cpu_to_le32(np->pid);
  profile->PersistentFileId = np->persistent_fid;
  profile->VolatileFileId = np->volatile_fid;
  profile->WriteChannelInfoOffset = 0;
  profile->WriteChannelInfoLength = 0;
  profile->Channel = 0;
  profile->Length = cpu_to_le32(np->length);
  profile->Offset = cpu_to_le64(np->offset);
  profile->DataOffset = cpu_to_le16(offsetof(struct smb2_write_req, Buffer));
  profile->RemainingBytes = 0;
  trace_smb3_write_enter(position, np->persistent_fid, np->tcon->tid,
                         np->tcon->ses->Suid, np->offset, np->length);
  unpack_streams[0].port = (char *)profile; /* 1 for Buffer */
  unpack_streams[0].to = pp - 1;
  memset(&min, 0, sizeof(struct smb_rqst));
  min.nb = unpack_streams;
  min.sockfd = file + 1;
  timestamp = cifs_send_recv(position, np->tcon->ses, &min, &green_primary,
                             channels, &verdef);
  o = (struct smb2_write_rsp *)verdef.port;
  if (timestamp) {
    trace_smb3_write_err(position, profile->PersistentFileId, np->tcon->tid,
                         np->tcon->ses->Suid, np->offset, np->length,
                         timestamp);
    cifs_stats_fail_inc(np->tcon, SMB2_WRITE_HE);
    cifs_dbg(VFS, "Send error in write = %d\n", timestamp);
  } else {
    *channel = le32_to_cpu(o->DataLength);
    trace_smb3_write_done(position, profile->PersistentFileId, np->tcon->tid,
                          np->tcon->ses->Suid, np->offset, *channel);
  }
  cifs_small_buf_release(profile);
  free_rsp_buf(green_primary, o);
  return timestamp;
}