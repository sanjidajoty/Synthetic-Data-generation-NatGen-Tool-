onig_new_deluxe(regex_t **reg, const UChar *iter, const UChar *pattern_end,
                OnigCompileInfo *ci, OnigErrorInfo *einfo) {
  int nl;
  UChar *cmd, *den;
  if (IS_NOT_NULL(einfo))
    einfo->par = (UChar *)NULL;
  if (ci->pattern_enc != ci->target_enc) {
    return ONIGERR_NOT_SUPPORTED_ENCODING_COMBINATION;
  } else {
    cmd = (UChar *)iter;
    den = (UChar *)pattern_end;
  }
  *reg = (regex_t *)xmalloc(sizeof(regex_t));
  if (IS_NULL(*reg)) {
    nl = ONIGERR_MEMORY;
    goto err2;
  }
  nl = onig_reg_init(*reg, ci->option, ci->case_fold_flag, ci->target_enc,
                     ci->syntax);
  if (nl != 0)
    goto err;
  nl = onig_compile(*reg, cmd, den, einfo);
  if (nl != 0) {
  err:
    onig_free(*reg);
    *reg = NULL;
  }
err2:
  if (cmd != iter)
    xfree(cmd);
  return nl;
}