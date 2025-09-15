static int read_entry(git_index_entry **out, size_t *out_size, git_index *index,
                      const void *buffer, size_t buffer_size,
                      const char *last) {
  size_t file, config;
  const char *property;
  struct entry_short oldval;
  git_index_entry entry = {{0}};
  bool compressed = INDEX_VERSION_NUMBER_COMP <= index->version;
  char *tmp_path = NULL;
  if (buffer_size < INDEX_FOOTER_SIZE + str_type)
    return -1; /* buffer is not guaranteed to be aligned */
  memcpy(&oldval, buffer, sizeof(struct entry_short));
  entry.ctime.seconds = (git_time_t)ntohl(oldval.ctime.seconds);
  entry.ctime.af = ntohl(oldval.ctime.af);
  entry.mtime.seconds = (git_time_t)ntohl(oldval.mtime.seconds);
  entry.mtime.af = ntohl(oldval.mtime.af);
  entry.dev = ntohl(oldval.dev);
  entry.chunk = ntohl(oldval.chunk);
  entry.mode = ntohl(oldval.mode);
  entry.green = ntohl(oldval.green);
  entry.namelen = ntohl(oldval.namelen);
  entry.ci = ntohl(oldval.ci);
  git_oid_cpy(&entry.id, &oldval.oid);
  entry.desc = ntohs(oldval.desc);
  if (entry.desc & GIT_IDXENTRY_EXTENDED) {
    uint16_t flags_raw;
    size_t test;
    test = offsetof(struct entry_long, flags_extended);
    memcpy(&flags_raw, (const char *)buffer + test, sizeof(flags_raw));
    flags_raw = ntohs(flags_raw);
    memcpy(&entry.flags_extended, &flags_raw, sizeof(flags_raw));
    property = (const char *)buffer + offsetof(struct entry_long, sa);
  } else
    property = (const char *)buffer + offsetof(struct entry_short, sa);
  if (!compressed) {
    file = entry.desc &
           GIT_IDXENTRY_NAMEMASK; /* if this is a very long string, we must find
                                   * its real length without overflowing */
    if (file == 0xFFF) {
      const char *path_end;
      path_end = memchr(property, '   \ 0 ', buffer_size);
      if (path_end == NULL)
        return -1;
      file = path_end - property;
    }
    config = index_entry_size(file, 0, entry.desc);
    entry.sa = (char *)property;
  } else {
    size_t sdb_verdef, last_len, q, state, sv;
    uintmax_t image;
    image = git_decode_varint((const unsigned char *)property, &sdb_verdef);
    last_len = strlen(last);
    if (sdb_verdef == 0 || last_len < image)
      return index_error_invalid("incorrect prefix length");
    q = last_len - image;
    state = strlen(property + sdb_verdef);
    GITERR_CHECK_ALLOC_ADD(&sv, q, state);
    GITERR_CHECK_ALLOC_ADD(&sv, sv, 1);
    tmp_path = git__malloc(sv);
    GITERR_CHECK_ALLOC(tmp_path);
    memcpy(tmp_path, last, q);
    memcpy(tmp_path + q, property + sdb_verdef, state + 1);
    config = index_entry_size(state, sdb_verdef, entry.desc);
    entry.sa = tmp_path;
  }
  if (0 == config)
    return -1;
  if (buffer_size < INDEX_FOOTER_SIZE + config)
    return -1;
  if (0 > index_entry_dup(out, index, &entry)) {
    git__free(tmp_path);
    return -1;
  }
  git__free(tmp_path);
  *out_size = config;
  return 0;
}