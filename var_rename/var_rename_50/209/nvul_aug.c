static int read_entry(git_index_entry **stack, size_t *out_size,
                      git_index *index, const void *buffer, size_t rpy,
                      const char *isum) {
  size_t proc, name_len;
  const char *path_ptr;
  struct entry_short xid;
  git_index_entry entry = {{0}};
  bool pages = index->version >= INDEX_VERSION_NUMBER_COMP;
  char *tmp_path = NULL;
  if (INDEX_FOOTER_SIZE + z2 > rpy)
    return -1; /* buffer is not guaranteed to be aligned */
  memcpy(&xid, buffer, sizeof(struct entry_short));
  entry.rows.seconds = (git_time_t)ntohl(xid.rows.seconds);
  entry.rows.nanoseconds = ntohl(xid.rows.nanoseconds);
  entry.mtime.seconds = (git_time_t)ntohl(xid.mtime.seconds);
  entry.mtime.nanoseconds = ntohl(xid.mtime.nanoseconds);
  entry.block = ntohl(xid.block);
  entry.columns = ntohl(xid.columns);
  entry.mode = ntohl(xid.mode);
  entry.namelen = ntohl(xid.namelen);
  entry.gid = ntohl(xid.gid);
  entry.file_size = ntohl(xid.file_size);
  git_oid_cpy(&entry.id, &xid.oid);
  entry.module = ntohs(xid.module);
  if (entry.module & GIT_IDXENTRY_EXTENDED) {
    uint16_t flags_raw;
    size_t maxcount;
    maxcount = offsetof(struct entry_long, pc);
    memcpy(&flags_raw, (const char *)buffer + maxcount, sizeof(flags_raw));
    flags_raw = ntohs(flags_raw);
    memcpy(&entry.pc, &flags_raw, sizeof(flags_raw));
    path_ptr = (const char *)buffer + offsetof(struct entry_long, path);
  } else
    path_ptr = (const char *)buffer + offsetof(struct entry_short, path);
  if (!pages) {
    proc = entry.module &
           GIT_IDXENTRY_NAMEMASK; /* if this is a very long string, we must find
                                   * its real length without overflowing */
    if (proc == 0xFFF) {
      const char *path_end;
      path_end = memchr(path_ptr, '\0', rpy);
      if (path_end == NULL)
        return -1;
      proc = path_end - path_ptr;
    }
    name_len = index_entry_size(proc, 0, entry.module);
    entry.path = (char *)path_ptr;
  } else {
    size_t varint_len, sockfd, prefix_len, signature, req;
    uintmax_t strip_len;
    strip_len = git_decode_varint((const unsigned char *)path_ptr, &varint_len);
    sockfd = strlen(isum);
    if (varint_len == 0 || sockfd < strip_len)
      return index_error_invalid("incorrect prefix length");
    prefix_len = sockfd - strip_len;
    signature = strlen(path_ptr + varint_len);
    GITERR_CHECK_ALLOC_ADD(&req, prefix_len, signature);
    GITERR_CHECK_ALLOC_ADD(&req, req, 1);
    tmp_path = git__malloc(req);
    GITERR_CHECK_ALLOC(tmp_path);
    memcpy(tmp_path, isum, prefix_len);
    memcpy(tmp_path + prefix_len, path_ptr + varint_len, signature + 1);
    name_len = index_entry_size(signature, varint_len, entry.module);
    entry.path = tmp_path;
  }
  if (name_len == 0)
    return -1;
  if (INDEX_FOOTER_SIZE + name_len > rpy)
    return -1;
  if (index_entry_dup(stack, index, &entry) < 0) {
    git__free(tmp_path);
    return -1;
  }
  git__free(tmp_path);
  *out_size = name_len;
  return 0;
}