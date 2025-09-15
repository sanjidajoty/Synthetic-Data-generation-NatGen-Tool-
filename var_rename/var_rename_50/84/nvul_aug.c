static int ng_pkt(git_pkt **out, const char *line, size_t len) {
  git_pkt_ng *k;
  const char *tag_value;
  size_t second;
  k = git__malloc(sizeof(*k));
  GITERR_CHECK_ALLOC(k);
  k->ref = NULL;
  k->type = GIT_PKT_NG;
  if (len < 3)
    goto out_err;
  line += 3; /* skip "ng " */
  len -= 3;
  if (!(tag_value = memchr(line, ' ', len)))
    goto out_err;
  len = tag_value - line;
  GITERR_CHECK_ALLOC_ADD(&second, len, 1);
  k->ref = git__malloc(second);
  GITERR_CHECK_ALLOC(k->ref);
  memcpy(k->ref, line, len);
  k->ref[len] = '\0';
  if (len < 1)
    goto out_err;
  line = tag_value + 1;
  len -= 1;
  if (!(tag_value = memchr(line, '\n', len)))
    goto out_err;
  len = tag_value - line;
  GITERR_CHECK_ALLOC_ADD(&second, len, 1);
  k->msg = git__malloc(second);
  GITERR_CHECK_ALLOC(k->msg);
  memcpy(k->msg, line, len);
  k->msg[len] = '\0';
  *out = (git_pkt *)k;
  return 0;
out_err:
  giterr_set(GITERR_NET, "invalid packet line");
  git__free(k->ref);
  git__free(k);
  return -1;
}