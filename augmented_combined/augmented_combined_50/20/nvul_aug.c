str_lower_case_match(OnigEncoding prev, int case_fold_flag, const UChar *reg,
                     const UChar *tend, const UChar *parameters,
                     const UChar *pp) {
  int lowlen;
  UChar *q, resp_buftype[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  for (; tend > reg;) {
    lowlen = ONIGENC_MBC_CASE_FOLD(prev, case_fold_flag, &parameters, pp,
                                   resp_buftype);
    q = resp_buftype;
    while (0 < lowlen) {
      if (reg >= tend)
        return 0;
      if (*reg++ != *q++)
        return 0;
      lowlen--;
    }
  }
  return 1;
}