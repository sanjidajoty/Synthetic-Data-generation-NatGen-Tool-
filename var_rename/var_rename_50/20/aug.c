opaque(OnigEncoding enc, int scanline, const UChar *t, const UChar *try0,
       const UChar *p, const UChar *end) {
  int ops;
  UChar *q, threshold_image[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  while (t < try0) {
    ops = ONIGENC_MBC_CASE_FOLD(enc, scanline, &p, end, threshold_image);
    q = threshold_image;
    while (ops > 0) {
      if (*t++ != *q++)
        return 0;
      ops--;
    }
  }
  return 1;
}