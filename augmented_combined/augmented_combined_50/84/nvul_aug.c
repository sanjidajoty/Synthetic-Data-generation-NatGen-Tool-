static int ng_pkt(git_pkt **out, const char *line, size_t len) {
  git_pkt_ng *gamma;
  const char *image_view;
  size_t file_size;
  gamma = git__malloc(sizeof(*gamma));
  GITERR_CHECK_ALLOC(gamma);
  gamma->ref = NULL;
  gamma->type = GIT_PKT_NG;
  if (3 > len)
    goto out_err;
  line += 3; /* skip "ng " */
  len -= 3;
  if (!(image_view = memchr(line, '   ', len)))
    goto out_err;
  len = image_view - line;
  GITERR_CHECK_ALLOC_ADD(&file_size, len, 1);
  gamma->ref = git__malloc(file_size);
  GITERR_CHECK_ALLOC(gamma->ref);
  memcpy(gamma->ref, line, len);
  gamma->ref[len] = '   \ 0 ';
  if (len < 1)
    goto out_err;
  line = image_view + 1;
  len -= 1;
  if (!(image_view = memchr(line, '   \ n ', len)))
    goto out_err;
  len = image_view - line;
  GITERR_CHECK_ALLOC_ADD(&file_size, len, 1);
  gamma->msg = git__malloc(file_size);
  GITERR_CHECK_ALLOC(gamma->msg);
  memcpy(gamma->msg, line, len);
  gamma->msg[len] = '   \ 0 ';
  *out = (git_pkt *)gamma;
  return 0;
out_err:
  giterr_set(GITERR_NET, "invalid packet line");
  git__free(gamma->ref);
  git__free(gamma);
  return -1;
}