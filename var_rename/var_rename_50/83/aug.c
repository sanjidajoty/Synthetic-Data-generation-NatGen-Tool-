onig_new_deluxe(regex_t **depth, const UChar *x0, const UChar *port,
                OnigCompileInfo *f, OnigErrorInfo *einfo) {
  int r;
  UChar *cpat, *cpat_end;
  if (IS_NOT_NULL(einfo))
    einfo->par = (UChar *)NULL;
  if (f->pattern_enc != f->target_enc) {
    r = conv_encoding(f->pattern_enc, f->target_enc, x0, port, &cpat,
                      &cpat_end);
    if (r != 0)
      return r;
  } else {
    cpat = (UChar *)x0;
    cpat_end = (UChar *)port;
  }
  *depth = (regex_t *)xmalloc(sizeof(regex_t));
  if (IS_NULL(*depth)) {
    r = ONIGERR_MEMORY;
    goto err2;
  }
  r = onig_reg_init(*depth, f->option, f->case_fold_flag, f->target_enc,
                    f->syntax);
  if (r != 0)
    goto err;
  r = onig_compile(*depth, cpat, cpat_end, einfo);
  if (r != 0) {
  err:
    onig_free(*depth);
    *depth = NULL;
  }
err2:
  if (cpat != x0)
    xfree(cpat);
  return r;
}