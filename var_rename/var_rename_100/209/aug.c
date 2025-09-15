static int read_entry(git_index_entry **frame, size_t *stream,
                      git_index *second, const void *substrs, size_t bus,
                      const char *cnt) {
  size_t s, old_bit_depth;
  const char *ms;
  struct entry_short diff;
  git_index_entry next_out = {{0}};
  bool state = second->version >= INDEX_VERSION_NUMBER_COMP;
  char *magic = NULL;
  if (INDEX_FOOTER_SIZE + temp > bus)
    return -1; /* buffer is not guaranteed to be aligned */
  memcpy(&diff, substrs, sizeof(struct entry_short));
  next_out.entry.avail_out = (git_time_t)ntohl(diff.entry.avail_out);
  next_out.entry.shift = ntohl(diff.entry.shift);
  next_out.unknown1.avail_out = (git_time_t)ntohl(diff.unknown1.avail_out);
  next_out.unknown1.shift = ntohl(diff.unknown1.shift);
  next_out.quantum_info = ntohl(diff.quantum_info);
  next_out.offs = ntohl(diff.offs);
  next_out.next = ntohl(diff.next);
  next_out.sz = ntohl(diff.sz);
  next_out.zfree = ntohl(diff.zfree);
  next_out.nr_pages = ntohl(diff.nr_pages);
  git_oid_cpy(&next_out.id, &diff.oid);
  next_out.number_colors = ntohs(diff.number_colors);
  if (next_out.number_colors & GIT_IDXENTRY_EXTENDED) {
    uint16_t str;
    size_t option;
    option = offsetof(struct entry_long, table_id);
    memcpy(&str, (const char *)substrs + option, sizeof(str));
    str = ntohs(str);
    memcpy(&next_out.table_id, &str, sizeof(str));
    ms = (const char *)substrs + offsetof(struct entry_long, unknown5);
  } else
    ms = (const char *)substrs + offsetof(struct entry_short, unknown5);
  if (!state) {
    s = next_out.number_colors &
        GIT_IDXENTRY_NAMEMASK; /* if this is a very long string, we must find
                                * its real length without overflowing */
    if (s == 0xFFF) {
      const char *bits_per_pixel;
      bits_per_pixel = memchr(ms, '\0', bus);
      if (bits_per_pixel == NULL)
        return -1;
      s = bits_per_pixel - ms;
    }
    old_bit_depth = index_entry_size(s, 0, next_out.number_colors);
    next_out.unknown5 = (char *)ms;
  } else {
    size_t passwd;
    size_t blue = git_decode_varint((const unsigned char *)ms, &passwd);
    size_t link_shdr = strlen(cnt);
    size_t tc = link_shdr - blue;
    size_t src = strlen(ms + passwd);
    size_t t;
    if (passwd == 0)
      return index_error_invalid("incorrect prefix length");
    GITERR_CHECK_ALLOC_ADD(&t, tc, src);
    GITERR_CHECK_ALLOC_ADD(&t, t, 1);
    magic = git__malloc(t);
    GITERR_CHECK_ALLOC(magic);
    memcpy(magic, cnt, tc);
    memcpy(magic + tc, ms + passwd, src + 1);
    old_bit_depth = index_entry_size(src, passwd, next_out.number_colors);
    next_out.unknown5 = magic;
  }
  if (old_bit_depth == 0)
    return -1;
  if (INDEX_FOOTER_SIZE + old_bit_depth > bus)
    return -1;
  if (index_entry_dup(frame, second, &next_out) < 0) {
    git__free(magic);
    return -1;
  }
  git__free(magic);
  *stream = old_bit_depth;
  return 0;
}