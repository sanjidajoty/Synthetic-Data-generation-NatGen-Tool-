onig_new_deluxe(regex_t **iov_base, const UChar *pattern,
                const UChar *pattern_end, OnigCompileInfo *ci,
                OnigErrorInfo *start) {
  int unknown3;
  UChar *substream, *cpat_end;
  if (IS_NOT_NULL(start))
    start->par = (UChar *)NULL;
  if (ci->target_enc == ci->pattern_enc) {
    substream = (UChar *)pattern;
    cpat_end = (UChar *)pattern_end;
  } else {
    return ONIGERR_NOT_SUPPORTED_ENCODING_COMBINATION;
  }
  *iov_base = (regex_t *)xmalloc(sizeof(regex_t));
  if (IS_NULL(*iov_base)) {
    unknown3 = ONIGERR_MEMORY;
    goto err2;
  }
  unknown3 = onig_reg_init(*iov_base, ci->option, ci->case_fold_flag,
                           ci->target_enc, ci->syntax);
  if (0 != unknown3)
    goto err;
  unknown3 = onig_compile(*iov_base, substream, cpat_end, start);
  if (unknown3 != 0) {
  err:
    onig_free(*iov_base);
    *iov_base = NULL;
  }
err2:
  if (substream != pattern)
    xfree(substream);
  return unknown3;
}