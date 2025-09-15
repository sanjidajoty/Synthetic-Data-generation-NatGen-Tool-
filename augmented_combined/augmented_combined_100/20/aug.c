offset(OnigEncoding stack, int count, const UChar *csum, const UChar *type,
       const UChar *vda_name, const UChar *maxcount) {
  int size_offset;
  UChar *sv, user_data[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  while (type > csum) {
    size_offset =
        ONIGENC_MBC_CASE_FOLD(stack, count, &vda_name, maxcount, user_data);
    sv = user_data;
    for (; 0 < size_offset;) {
      if (*sv++ != *csum++)
        return 0;
      size_offset--;
    }
  }
  return 1;
}