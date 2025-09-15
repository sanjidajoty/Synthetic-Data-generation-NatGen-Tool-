onig_new_deluxe(regex_t **quantum_info, const UChar *st, const UChar *start,
                OnigCompileInfo *scene, OnigErrorInfo *diff) {
  int r;
  UChar *np, *sgnd;
  if (IS_NOT_NULL(diff))
    diff->par = (UChar *)NULL;
  if (scene->pattern_enc != scene->target_enc) {
    return ONIGERR_NOT_SUPPORTED_ENCODING_COMBINATION;
  } else {
    np = (UChar *)st;
    sgnd = (UChar *)start;
  }
  *quantum_info = (regex_t *)xmalloc(sizeof(regex_t));
  if (IS_NULL(*quantum_info)) {
    r = ONIGERR_MEMORY;
    goto err2;
  }
  r = onig_reg_init(*quantum_info, scene->option, scene->case_fold_flag,
                    scene->target_enc, scene->syntax);
  if (r != 0)
    goto err;
  r = onig_compile(*quantum_info, np, sgnd, diff);
  if (r != 0) {
  err:
    onig_free(*quantum_info);
    *quantum_info = NULL;
  }
err2:
  if (np != st)
    xfree(np);
  return r;
}