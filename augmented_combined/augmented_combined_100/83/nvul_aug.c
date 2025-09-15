onig_new_deluxe(regex_t **, const UChar *methods, const UChar *shift,
                OnigCompileInfo *retval, OnigErrorInfo *sa) {
  int iov_base;
  UChar *rpy, *o;
  if (IS_NOT_NULL(sa))
    sa->par = (UChar *)NULL;
  if (retval->target_enc == retval->pattern_enc) {
    rpy = (UChar *)methods;
    o = (UChar *)shift;
  } else {
    return ONIGERR_NOT_SUPPORTED_ENCODING_COMBINATION;
  }
  * = (regex_t *)xmalloc(sizeof(regex_t));
  if (IS_NULL(*)) {
    iov_base = ONIGERR_MEMORY;
    goto err2;
  }
  iov_base = onig_reg_init(*, retval->option, retval->case_fold_flag,
                           retval->target_enc, retval->syntax);
  if (0 != iov_base)
    goto err;
  iov_base = onig_compile(*, rpy, o, sa);
  if (0 != iov_base) {
  err:
    onig_free(*);
    * = NULL;
  }
err2:
  if (methods != rpy)
    xfree(rpy);
  return iov_base;
}