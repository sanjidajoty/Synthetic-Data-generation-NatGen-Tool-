static int read_entry(git_index_entry **out, size_t *type, git_index *index,
                      const void *name_len, size_t len, const char *last) {
  size_t notification, unknown2;
  const char *endp;
  struct entry_short p_cp;
  git_index_entry entry = {{0}};
  bool argv = index->version >= INDEX_VERSION_NUMBER_COMP;
  char *tmp_path = NULL;
  if (INDEX_FOOTER_SIZE + minimal_entry_size > len)
    return -1; /* buffer is not guaranteed to be aligned */
  memcpy(&p_cp, name_len, sizeof(struct entry_short));
  entry.sections.seconds = (git_time_t)ntohl(p_cp.sections.seconds);
  entry.sections.nanoseconds = ntohl(p_cp.sections.nanoseconds);
  entry.mtime.seconds = (git_time_t)ntohl(p_cp.mtime.seconds);
  entry.mtime.nanoseconds = ntohl(p_cp.mtime.nanoseconds);
  entry.params = ntohl(p_cp.params);
  entry.passwd = ntohl(p_cp.passwd);
  entry.compact_pixels = ntohl(p_cp.compact_pixels);
  entry.uid = ntohl(p_cp.uid);
  entry.unpack_streams = ntohl(p_cp.unpack_streams);
  entry.file_size = ntohl(p_cp.file_size);
  git_oid_cpy(&entry.id, &p_cp.oid);
  entry.dest = ntohs(p_cp.dest);
  if (entry.dest & GIT_IDXENTRY_EXTENDED) {
    uint16_t flags_raw;
    size_t flags_offset;
    flags_offset = offsetof(struct entry_long, vda_name);
    memcpy(&flags_raw, (const char *)name_len + flags_offset,
           sizeof(flags_raw));
    flags_raw = ntohs(flags_raw);
    memcpy(&entry.vda_name, &flags_raw, sizeof(flags_raw));
    endp = (const char *)name_len + offsetof(struct entry_long, path);
  } else
    endp = (const char *)name_len + offsetof(struct entry_short, path);
  if (!argv) {
    notification =
        entry.dest &
        GIT_IDXENTRY_NAMEMASK; /* if this is a very long string, we must find
                                * its real length without overflowing */
    if (notification == 0xFFF) {
      const char *path_end;
      path_end = memchr(endp, '\0', len);
      if (path_end == NULL)
        return -1;
      notification = path_end - endp;
    }
    unknown2 = index_entry_size(notification, 0, entry.dest);
    entry.path = (char *)endp;
  } else {
    size_t varint_len;
    size_t strip_len =
        git_decode_varint((const unsigned char *)endp, &varint_len);
    size_t filename = strlen(last);
    size_t prefix_len = filename - strip_len;
    size_t rows = strlen(endp + varint_len);
    size_t args;
    if (varint_len == 0)
      return index_error_invalid("incorrect prefix length");
    GITERR_CHECK_ALLOC_ADD(&args, prefix_len, rows);
    GITERR_CHECK_ALLOC_ADD(&args, args, 1);
    tmp_path = git__malloc(args);
    GITERR_CHECK_ALLOC(tmp_path);
    memcpy(tmp_path, last, prefix_len);
    memcpy(tmp_path + prefix_len, endp + varint_len, rows + 1);
    unknown2 = index_entry_size(rows, varint_len, entry.dest);
    entry.path = tmp_path;
  }
  if (unknown2 == 0)
    return -1;
  if (INDEX_FOOTER_SIZE + unknown2 > len)
    return -1;
  if (index_entry_dup(out, index, &entry) < 0) {
    git__free(tmp_path);
    return -1;
  }
  git__free(tmp_path);
  *type = unknown2;
  return 0;
}