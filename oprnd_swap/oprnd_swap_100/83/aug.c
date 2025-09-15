onig_new_deluxe(regex_t **reg, const UChar *pattern, const UChar *pattern_end,
                OnigCompileInfo *ci, OnigErrorInfo *einfo) {
  int r;
  UChar *cpat, *cpat_end;
  if (IS_NOT_NULL(einfo))
    einfo->par = (UChar *)NULL;
  if (ci->target_enc != ci->pattern_enc) {
    r = conv_encoding(ci->pattern_enc, ci->target_enc, pattern, pattern_end,
                      &cpat, &cpat_end);
    if (0 != r)
      return r;
  } else {
    cpat = (UChar *)pattern;
    cpat_end = (UChar *)pattern_end;
  }
  *reg = (regex_t *)xmalloc(sizeof(regex_t));
  if (IS_NULL(*reg)) {
    r = ONIGERR_MEMORY;
    goto err2;
  }
  r = onig_reg_init(*reg, ci->option, ci->case_fold_flag, ci->target_enc,
                    ci->syntax);
  if (0 != r)
    goto err;
  r = onig_compile(*reg, cpat, cpat_end, einfo);
  if (0 != r) {
  err:
    onig_free(*reg);
    *reg = NULL;
  }
err2:
  if (pattern != cpat)
    xfree(cpat);
  return r;
}