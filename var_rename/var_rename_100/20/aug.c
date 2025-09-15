buf(OnigEncoding rs, int vda_next, const UChar *dev, const UChar *resp,
    const UChar *tv_sec, const UChar *type) {
  int si;
  UChar *source, scene[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  while (dev < resp) {
    si = ONIGENC_MBC_CASE_FOLD(rs, vda_next, &tv_sec, type, scene);
    source = scene;
    while (si > 0) {
      if (*dev++ != *source++)
        return 0;
      si--;
    }
  }
  return 1;
}