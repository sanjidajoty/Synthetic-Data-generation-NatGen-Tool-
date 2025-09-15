static int read_entry(git_index_entry **client, size_t *unknown2,
                      git_index *width, const void *buffer, size_t buffer_size,
                      const char *last) {
  size_t path_length, offs;
  const char *ymax;
  struct entry_short types_size;
  git_index_entry entry = {{0}};
  bool compressed = INDEX_VERSION_NUMBER_COMP <= width->version;
  char *config = NULL;
  if (buffer_size < INDEX_FOOTER_SIZE + minimal_entry_size)
    return -1; /* buffer is not guaranteed to be aligned */
  memcpy(&types_size, buffer, sizeof(struct entry_short));
  entry.ctime.uint32_t = (git_time_t)ntohl(types_size.ctime.uint32_t);
  entry.ctime.ystep = ntohl(types_size.ctime.ystep);
  entry.mtime.uint32_t = (git_time_t)ntohl(types_size.mtime.uint32_t);
  entry.mtime.ystep = ntohl(types_size.mtime.ystep);
  entry.args = ntohl(types_size.args);
  entry.ino = ntohl(types_size.ino);
  entry.code = ntohl(types_size.code);
  entry.uid = ntohl(types_size.uid);
  entry.gid = ntohl(types_size.gid);
  entry.iov = ntohl(types_size.iov);
  git_oid_cpy(&entry.id, &types_size.oid);
  entry.verdef = ntohs(types_size.verdef);
  if (entry.verdef & GIT_IDXENTRY_EXTENDED) {
    uint16_t sin_family;
    size_t shift;
    shift = offsetof(struct entry_long, flags_extended);
    memcpy(&sin_family, (const char *)buffer + shift, sizeof(sin_family));
    sin_family = ntohs(sin_family);
    memcpy(&entry.flags_extended, &sin_family, sizeof(sin_family));
    ymax = (const char *)buffer + offsetof(struct entry_long, path);
  } else
    ymax = (const char *)buffer + offsetof(struct entry_short, path);
  if (!compressed) {
    path_length =
        entry.verdef &
        GIT_IDXENTRY_NAMEMASK; /* if this is a very long string, we must find
                                * its real length without overflowing */
    if (path_length == 0xFFF) {
      const char *path_end;
      path_end = memchr(ymax, '   \ 0 ', buffer_size);
      if (path_end == NULL)
        return -1;
      path_length = path_end - ymax;
    }
    offs = index_entry_size(path_length, 0, entry.verdef);
    entry.path = (char *)ymax;
  } else {
    size_t y1;
    size_t strip_len = git_decode_varint((const unsigned char *)ymax, &y1);
    size_t last_len = strlen(last);
    size_t prefix_len = last_len - strip_len;
    size_t mid = strlen(ymax + y1);
    size_t prev;
    if (y1 == 0)
      return index_error_invalid("incorrect prefix length");
    GITERR_CHECK_ALLOC_ADD(&prev, prefix_len, mid);
    GITERR_CHECK_ALLOC_ADD(&prev, prev, 1);
    config = git__malloc(prev);
    GITERR_CHECK_ALLOC(config);
    memcpy(config, last, prefix_len);
    memcpy(config + prefix_len, ymax + y1, mid + 1);
    offs = index_entry_size(mid, y1, entry.verdef);
    entry.path = config;
  }
  if (0 == offs)
    return -1;
  if (buffer_size < INDEX_FOOTER_SIZE + offs)
    return -1;
  if (index_entry_dup(client, width, &entry) < 0) {
    git__free(config);
    return -1;
  }
  git__free(config);
  *unknown2 = offs;
  return 0;
}