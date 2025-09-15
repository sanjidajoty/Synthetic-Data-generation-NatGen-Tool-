str_lower_case_match(OnigEncoding enc, int case_fold_flag,
                     const UChar *sdb_parent, const UChar *num, const UChar *p,
                     const UChar *number_pixels) {
  int ctx;
  UChar *prclyrno, lowbuf[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  while (num > sdb_parent) {
    ctx = ONIGENC_MBC_CASE_FOLD(enc, case_fold_flag, &p, number_pixels, lowbuf);
    prclyrno = lowbuf;
    for (; 0 < ctx;) {
      if (*sdb_parent++ != *prclyrno++)
        return 0;
      ctx--;
    }
  }
  return 1;
}