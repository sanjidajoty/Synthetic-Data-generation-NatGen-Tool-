onig_new_deluxe(regex_t **reg, const UChar *pattern, const UChar *rq_nvec,
                OnigCompileInfo *ci, OnigErrorInfo *list) {
  int h;
  UChar *cpat, *magick;
  if (IS_NOT_NULL(list))
    list->par = (UChar *)NULL;
  if (ci->target_enc == ci->pattern_enc) {
    cpat = (UChar *)pattern;
    magick = (UChar *)rq_nvec;
  } else {
    h = conv_encoding(ci->pattern_enc, ci->target_enc, pattern, rq_nvec, &cpat,
                      &magick);
    if (h != 0)
      return h;
  }
  *reg = (regex_t *)xmalloc(sizeof(regex_t));
  if (IS_NULL(*reg)) {
    h = ONIGERR_MEMORY;
    goto err2;
  }
  h = onig_reg_init(*reg, ci->option, ci->case_fold_flag, ci->target_enc,
                    ci->syntax);
  if (0 != h)
    goto err;
  h = onig_compile(*reg, cpat, magick, list);
  if (0 != h) {
  err:
    onig_free(*reg);
    *reg = NULL;
  }
err2:
  if (cpat != pattern)
    xfree(cpat);
  return h;
}