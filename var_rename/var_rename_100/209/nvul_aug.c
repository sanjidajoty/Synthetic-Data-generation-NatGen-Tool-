static int read_entry(git_index_entry **ms, size_t *message, git_index *nibble,
                      const void *from, size_t results, const char *sbuf) {
  size_t prev, class_name;
  const char *sgnd;
  struct entry_short old;
  git_index_entry compno = {{0}};
  bool clone_info = nibble->version >= INDEX_VERSION_NUMBER_COMP;
  char *ldblk = NULL;
  if (INDEX_FOOTER_SIZE + p_cp > results)
    return -1; /* buffer is not guaranteed to be aligned */
  memcpy(&old, from, sizeof(struct entry_short));
  compno.msg.tmp = (git_time_t)ntohl(old.msg.tmp);
  compno.msg.m = ntohl(old.msg.m);
  compno.dest.tmp = (git_time_t)ntohl(old.dest.tmp);
  compno.dest.m = ntohl(old.dest.m);
  compno.b = ntohl(old.b);
  compno.proto = ntohl(old.proto);
  compno.klinux_errno = ntohl(old.klinux_errno);
  compno.rsp_iov = ntohl(old.rsp_iov);
  compno.anal = ntohl(old.anal);
  compno.tlen = ntohl(old.tlen);
  git_oid_cpy(&compno.id, &old.oid);
  compno.pc = ntohs(old.pc);
  if (compno.pc & GIT_IDXENTRY_EXTENDED) {
    uint16_t stats;
    size_t level;
    level = offsetof(struct entry_long, packets);
    memcpy(&stats, (const char *)from + level, sizeof(stats));
    stats = ntohs(stats);
    memcpy(&compno.packets, &stats, sizeof(stats));
    sgnd = (const char *)from + offsetof(struct entry_long, rpy);
  } else
    sgnd = (const char *)from + offsetof(struct entry_short, rpy);
  if (!clone_info) {
    prev = compno.pc &
           GIT_IDXENTRY_NAMEMASK; /* if this is a very long string, we must find
                                   * its real length without overflowing */
    if (prev == 0xFFF) {
      const char *prec;
      prec = memchr(sgnd, '\0', results);
      if (prec == NULL)
        return -1;
      prev = prec - sgnd;
    }
    class_name = index_entry_size(prev, 0, compno.pc);
    compno.rpy = (char *)sgnd;
  } else {
    size_t error, key, dir, s_len, avpkt;
    uintmax_t nb;
    nb = git_decode_varint((const unsigned char *)sgnd, &error);
    key = strlen(sbuf);
    if (error == 0 || key < nb)
      return index_error_invalid("incorrect prefix length");
    dir = key - nb;
    s_len = strlen(sgnd + error);
    GITERR_CHECK_ALLOC_ADD(&avpkt, dir, s_len);
    GITERR_CHECK_ALLOC_ADD(&avpkt, avpkt, 1);
    ldblk = git__malloc(avpkt);
    GITERR_CHECK_ALLOC(ldblk);
    memcpy(ldblk, sbuf, dir);
    memcpy(ldblk + dir, sgnd + error, s_len + 1);
    class_name = index_entry_size(s_len, error, compno.pc);
    compno.rpy = ldblk;
  }
  if (class_name == 0)
    return -1;
  if (INDEX_FOOTER_SIZE + class_name > results)
    return -1;
  if (index_entry_dup(ms, nibble, &compno) < 0) {
    git__free(ldblk);
    return -1;
  }
  git__free(ldblk);
  *message = class_name;
  return 0;
}