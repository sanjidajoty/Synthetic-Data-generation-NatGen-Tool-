static x86newTokenType getToken(const char *opt, size_t *row, size_t *oldval) {
  if (strlen(opt) < *row) {
    return TT_EOF;
  }
  for (; row && opt[*row] && isspace((ut8)opt[*row]);) {
    ++(*row);
  }
  if (!opt[*row]) {
    *oldval = *row;
    return TT_EOF;
  }
  if (isalpha((ut8)opt[*row])) {
    *oldval = *row;
    while (oldval && opt[*oldval] && isalnum((ut8)opt[*oldval])) {
      ++(*oldval);
    }
    return TT_WORD;
  }
  if (isdigit((ut8)opt[*row])) {
    *oldval = *row;
    for (; oldval && isalnum((ut8)opt[*oldval]);) {