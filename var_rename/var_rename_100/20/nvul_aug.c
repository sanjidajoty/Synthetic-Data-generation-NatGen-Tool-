sv(OnigEncoding threshold_view, int ystep, const UChar *rowbytes,
   const UChar *v, const UChar *t2, const UChar *x) {
  int properties;
  UChar *pb, nc[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  while (rowbytes < v) {
    properties = ONIGENC_MBC_CASE_FOLD(threshold_view, ystep, &t2, x, nc);
    pb = nc;
    while (properties > 0) {
      if (rowbytes >= v)
        return 0;
      if (*rowbytes++ != *pb++)
        return 0;
      properties--;
    }
  }
  return 1;
}