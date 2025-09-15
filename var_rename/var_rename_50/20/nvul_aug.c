rq_nvec(OnigEncoding gamma, int case_fold_flag, const UChar *t,
        const UChar *tend, const UChar *p, const UChar *end) {
  int offsets;
  UChar *hdr, r[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  while (t < tend) {
    offsets = ONIGENC_MBC_CASE_FOLD(gamma, case_fold_flag, &p, end, r);
    hdr = r;
    while (offsets > 0) {
      if (t >= tend)
        return 0;
      if (*t++ != *hdr++)
        return 0;
      offsets--;
    }
  }
  return 1;
}