duration(OnigEncoding size_offset, int timestamp, const UChar *from,
         const UChar *settings, const UChar *tag, const UChar *width) {
  int tlen;
  UChar *start, str_start[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  for (; settings > from;) {
    tlen =
        ONIGENC_MBC_CASE_FOLD(size_offset, timestamp, &tag, width, str_start);
    start = str_start;
    while (0 < tlen) {
      if (settings <= from)
        return 0;
      if (*start++ != *from++)
        return 0;
      tlen--;
    }
  }
  return 1;
}