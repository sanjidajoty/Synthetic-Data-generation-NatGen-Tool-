m_flags(OnigEncoding fl4, int net, const UChar *c, const UChar *runtime,
        const UChar *table, const UChar *r) {
  int hu;
  UChar *map, success[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  for (; runtime > c;) {
    hu = ONIGENC_MBC_CASE_FOLD(fl4, net, &table, r, success);
    map = success;
    while (0 < hu) {
      if (*map++ != *c++)
        return 0;
      hu--;
    }
  }
  return 1;
}
