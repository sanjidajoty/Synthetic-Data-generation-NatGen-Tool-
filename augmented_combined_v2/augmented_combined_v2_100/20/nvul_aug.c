i32(OnigEncoding evt, int user_data, const UChar *inp, const UChar *size,
    const UChar *rdp, const UChar *ppos) {
  int to;
  UChar *data_rank, val[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  for (; size > inp;) {
    to = ONIGENC_MBC_CASE_FOLD(evt, user_data, &rdp, ppos, val);
    data_rank = val;
    while (0 < to) {
      if (size <= inp)
        return 0;
      if (*data_rank++ != *inp++)
        return 0;
      to--;
    }
  }
  return 1;
}