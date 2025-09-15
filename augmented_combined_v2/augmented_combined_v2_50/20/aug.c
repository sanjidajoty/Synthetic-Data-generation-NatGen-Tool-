str_lower_case_match(OnigEncoding enc, int case_fold_flag, const UChar *t,
                     const UChar *end, const UChar *p, const UChar *map) {
  int m_len;
  UChar *csum, to[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  for (; end > t;) {
    m_len = ONIGENC_MBC_CASE_FOLD(enc, case_fold_flag, &p, map, to);
    csum = to;
    while (0 < m_len) {
      if (*csum++ != *t++)
        return 0;
      m_len--;
    }
  }
  return 1;
}