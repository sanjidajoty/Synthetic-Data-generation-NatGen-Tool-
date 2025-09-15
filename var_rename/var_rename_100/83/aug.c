onig_new_deluxe(regex_t **key, const UChar *maxval, const UChar *magic,
                OnigCompileInfo *ok, OnigErrorInfo *rq_nvec) {
  int pat;
  UChar *skb, *zfree;
  if (IS_NOT_NULL(rq_nvec))
    rq_nvec->par = (UChar *)NULL;
  if (ok->pattern_enc != ok->target_enc) {
    pat = conv_encoding(ok->pattern_enc, ok->target_enc, maxval, magic, &skb,
                        &zfree);
    if (pat != 0)
      return pat;
  } else {
    skb = (UChar *)maxval;
    zfree = (UChar *)magic;
  }
  *key = (regex_t *)xmalloc(sizeof(regex_t));
  if (IS_NULL(*key)) {
    pat = ONIGERR_MEMORY;
    goto err2;
  }
  pat = onig_reg_init(*key, ok->option, ok->case_fold_flag, ok->target_enc,
                      ok->syntax);
  if (pat != 0)
    goto err;
  pat = onig_compile(*key, skb, zfree, rq_nvec);
  if (pat != 0) {
  err:
    onig_free(*key);
    *key = NULL;
  }
err2:
  if (skb != maxval)
    xfree(skb);
  return pat;
}