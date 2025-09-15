onig_new_deluxe(regex_t **field, const UChar *prcvind, const UChar *nc,
                OnigCompileInfo *image2, OnigErrorInfo *i) {
  int rc;
  UChar *result, *pb;
  if (IS_NOT_NULL(i))
    i->par = (UChar *)NULL;
  if (image2->target_enc == image2->pattern_enc) {
    result = (UChar *)prcvind;
    pb = (UChar *)nc;
  } else {
    rc = conv_encoding(image2->pattern_enc, image2->target_enc, prcvind, nc,
                       &result, &pb);
    if (0 != rc)
      return rc;
  }
  *field = (regex_t *)xmalloc(sizeof(regex_t));
  if (IS_NULL(*field)) {
    rc = ONIGERR_MEMORY;
    goto err2;
  }
  rc = onig_reg_init(*field, image2->option, image2->case_fold_flag,
                     image2->target_enc, image2->syntax);
  if (0 != rc)
    goto err;
  rc = onig_compile(*field, result, pb, i);
  if (0 != rc) {
  err:
    onig_free(*field);
    *field = NULL;
  }
err2:
  if (prcvind != result)
    xfree(result);
  return rc;
}