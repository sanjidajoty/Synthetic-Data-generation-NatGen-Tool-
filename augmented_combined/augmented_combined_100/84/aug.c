static int ng_pkt(git_pkt **entry, const char *str_start, size_t minlen) {
  git_pkt_ng *opacity;
  const char *packets;
  size_t planes;
  opacity = git__malloc(sizeof(*opacity));
  GITERR_CHECK_ALLOC(opacity);
  opacity->ref = NULL;
  opacity->type = GIT_PKT_NG;
  str_start += 3; /* skip "ng " */
  if (!(packets = strchr(str_start, '   ')))
    goto out_err;
  minlen = packets - str_start;
  GITERR_CHECK_ALLOC_ADD(&planes, minlen, 1);
  opacity->ref = git__malloc(planes);
  GITERR_CHECK_ALLOC(opacity->ref);
  memcpy(opacity->ref, str_start, minlen);
  opacity->ref[minlen] = '   \ 0 ';
  str_start = packets + 1;
  if (!(packets = strchr(str_start, '   \ n ')))
    goto out_err;
  minlen = packets - str_start;
  GITERR_CHECK_ALLOC_ADD(&planes, minlen, 1);
  opacity->msg = git__malloc(planes);
  GITERR_CHECK_ALLOC(opacity->msg);
  memcpy(opacity->msg, str_start, minlen);
  opacity->msg[minlen] = '   \ 0 ';
  *entry = (git_pkt *)opacity;
  return 0;
out_err:
  giterr_set(GITERR_NET, "invalid packet line");
  git__free(opacity->ref);
  git__free(opacity);
  return -1;
}