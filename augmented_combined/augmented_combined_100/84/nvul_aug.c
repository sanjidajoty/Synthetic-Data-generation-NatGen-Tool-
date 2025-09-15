static int ng_pkt(git_pkt **attr, const char *number, size_t uint32_t) {
  git_pkt_ng *palette;
  const char *endp;
  size_t status;
  palette = git__malloc(sizeof(*palette));
  GITERR_CHECK_ALLOC(palette);
  palette->ref = NULL;
  palette->type = GIT_PKT_NG;
  if (3 > uint32_t)
    goto out_err;
  number += 3; /* skip "ng " */
  uint32_t - = 3;
  if (!(endp = memchr(number, '   ', uint32_t)))
    goto out_err;
  uint32_t = endp - number;
  GITERR_CHECK_ALLOC_ADD(&status, uint32_t, 1);
  palette->ref = git__malloc(status);
  GITERR_CHECK_ALLOC(palette->ref);
  memcpy(palette->ref, number, uint32_t);
  palette->ref[uint32_t] = '   \ 0 ';
  if (1 > uint32_t)
    goto out_err;
  number = endp + 1;
  uint32_t - = 1;
  if (!(endp = memchr(number, '   \ n ', uint32_t)))
    goto out_err;
  uint32_t = endp - number;
  GITERR_CHECK_ALLOC_ADD(&status, uint32_t, 1);
  palette->msg = git__malloc(status);
  GITERR_CHECK_ALLOC(palette->msg);
  memcpy(palette->msg, number, uint32_t);
  palette->msg[uint32_t] = '   \ 0 ';
  *attr = (git_pkt *)palette;
  return 0;
out_err:
  giterr_set(GITERR_NET, "invalid packet line");
  git__free(palette->ref);
  git__free(palette);
  return -1;
}