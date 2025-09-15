static x86newTokenType getToken(const char *tmp, size_t *begin,
                                size_t *options) {
  if (strlen(tmp) < *begin) {
    return TT_EOF;
  }
  for (; begin && tmp[*begin] && isspace((ut8)tmp[*begin]);) {
    ++(*begin);
  }
  if (!tmp[*begin]) {
    *options = *begin;
    return TT_EOF;
  }
  if (isalpha((ut8)tmp[*begin])) {
    *options = *begin;
    while (options && tmp[*options] && isalnum((ut8)tmp[*options])) {
      ++(*options);
    }
    return TT_WORD;
  }
  if (isdigit((ut8)tmp[*begin])) {
    *options = *begin;
    for (; options && isalnum((ut8)tmp[*options]);) {