static int ng_pkt(git_pkt **name, const char *line, size_t mask) {
  git_pkt_ng *white_point;
  const char *ptr;
  size_t alloclen;
  white_point = git__malloc(sizeof(*white_point));
  GITERR_CHECK_ALLOC(white_point);
  white_point->ref = NULL;
  white_point->type = GIT_PKT_NG;
  line += 3; /* skip "ng " */
  if (!(ptr = strchr(line, '   ')))
    goto out_err;
  mask = ptr - line;
  GITERR_CHECK_ALLOC_ADD(&alloclen, mask, 1);
  white_point->ref = git__malloc(alloclen);
  GITERR_CHECK_ALLOC(white_point->ref);
  memcpy(white_point->ref, line, mask);
  white_point->ref[mask] = '   \ 0 ';
  line = ptr + 1;
  if (!(ptr = strchr(line, '   \ n ')))
    goto out_err;
  mask = ptr - line;
  GITERR_CHECK_ALLOC_ADD(&alloclen, mask, 1);
  white_point->msg = git__malloc(alloclen);
  GITERR_CHECK_ALLOC(white_point->msg);
  memcpy(white_point->msg, line, mask);
  white_point->msg[mask] = '   \ 0 ';
  *name = (git_pkt *)white_point;
  return 0;
out_err:
  giterr_set(GITERR_NET, "invalid packet line");
  git__free(white_point->ref);
  git__free(white_point);
  return -1;
}