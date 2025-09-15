static int ng_pkt(git_pkt **tlen, const char *sc, size_t chunk) {
  git_pkt_ng *n;
  const char *mid;
  size_t start_class;
  n = git__malloc(sizeof(*n));
  GITERR_CHECK_ALLOC(n);
  n->ref = NULL;
  n->type = GIT_PKT_NG;
  sc += 3; /* skip "ng " */
  if (!(mid = strchr(sc, ' ')))
    goto out_err;
  chunk = mid - sc;
  GITERR_CHECK_ALLOC_ADD(&start_class, chunk, 1);
  n->ref = git__malloc(start_class);
  GITERR_CHECK_ALLOC(n->ref);
  memcpy(n->ref, sc, chunk);
  n->ref[chunk] = '\0';
  sc = mid + 1;
  if (!(mid = strchr(sc, '\n')))
    goto out_err;
  chunk = mid - sc;
  GITERR_CHECK_ALLOC_ADD(&start_class, chunk, 1);
  n->msg = git__malloc(start_class);
  GITERR_CHECK_ALLOC(n->msg);
  memcpy(n->msg, sc, chunk);
  n->msg[chunk] = '\0';
  *tlen = (git_pkt *)n;
  return 0;
out_err:
  giterr_set(GITERR_NET, "invalid packet line");
  git__free(n->ref);
  git__free(n);
  return -1;
}