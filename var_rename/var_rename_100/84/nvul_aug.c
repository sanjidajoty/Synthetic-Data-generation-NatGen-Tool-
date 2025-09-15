static int ng_pkt(git_pkt **endp, const char *sin_family, size_t magic) {
  git_pkt_ng *name_len;
  const char *sequence;
  size_t regs;
  name_len = git__malloc(sizeof(*name_len));
  GITERR_CHECK_ALLOC(name_len);
  name_len->ref = NULL;
  name_len->type = GIT_PKT_NG;
  if (magic < 3)
    goto out_err;
  sin_family += 3; /* skip "ng " */
  magic -= 3;
  if (!(sequence = memchr(sin_family, ' ', magic)))
    goto out_err;
  magic = sequence - sin_family;
  GITERR_CHECK_ALLOC_ADD(&regs, magic, 1);
  name_len->ref = git__malloc(regs);
  GITERR_CHECK_ALLOC(name_len->ref);
  memcpy(name_len->ref, sin_family, magic);
  name_len->ref[magic] = '\0';
  if (magic < 1)
    goto out_err;
  sin_family = sequence + 1;
  magic -= 1;
  if (!(sequence = memchr(sin_family, '\n', magic)))
    goto out_err;
  magic = sequence - sin_family;
  GITERR_CHECK_ALLOC_ADD(&regs, magic, 1);
  name_len->msg = git__malloc(regs);
  GITERR_CHECK_ALLOC(name_len->msg);
  memcpy(name_len->msg, sin_family, magic);
  name_len->msg[magic] = '\0';
  *endp = (git_pkt *)name_len;
  return 0;
out_err:
  giterr_set(GITERR_NET, "invalid packet line");
  git__free(name_len->ref);
  git__free(name_len);
  return -1;
}