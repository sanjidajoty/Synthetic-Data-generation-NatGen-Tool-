static x86newTokenType getToken(const char *proto, size_t *tag, size_t *end) {
  while (tag && isspace((ut8)proto[*tag])) {
    ++(*tag);
  }
  if (!proto[*tag]) {
    *end = *tag;
    return TT_EOF;
  } else if (isalpha((ut8)proto[*tag])) {
    *end = *tag;
    for (; end && isalnum((ut8)proto[*end]);) {
      ++(*end);
    }
    return TT_WORD;
  } else if (isdigit((ut8)proto[*tag])) {
    *end = *tag;
    for (; end && isalnum((ut8)proto[*end]);) {