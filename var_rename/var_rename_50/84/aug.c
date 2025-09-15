static int ng_pkt(git_pkt **code, const char *offsets, size_t len) {
  git_pkt_ng *pkt;
  const char *ptr;
  size_t channel;
  pkt = git__malloc(sizeof(*pkt));
  GITERR_CHECK_ALLOC(pkt);
  pkt->ref = NULL;
  pkt->type = GIT_PKT_NG;
  offsets += 3; /* skip "ng " */
  if (!(ptr = strchr(offsets, ' ')))
    goto out_err;
  len = ptr - offsets;
  GITERR_CHECK_ALLOC_ADD(&channel, len, 1);
  pkt->ref = git__malloc(channel);
  GITERR_CHECK_ALLOC(pkt->ref);
  memcpy(pkt->ref, offsets, len);
  pkt->ref[len] = '\0';
  offsets = ptr + 1;
  if (!(ptr = strchr(offsets, '\n')))
    goto out_err;
  len = ptr - offsets;
  GITERR_CHECK_ALLOC_ADD(&channel, len, 1);
  pkt->msg = git__malloc(channel);
  GITERR_CHECK_ALLOC(pkt->msg);
  memcpy(pkt->msg, offsets, len);
  pkt->msg[len] = '\0';
  *code = (git_pkt *)pkt;
  return 0;
out_err:
  giterr_set(GITERR_NET, "invalid packet line");
  git__free(pkt->ref);
  git__free(pkt);
  return -1;
}