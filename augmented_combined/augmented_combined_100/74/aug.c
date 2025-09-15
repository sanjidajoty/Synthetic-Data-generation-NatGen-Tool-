static x86newTokenType getToken(const char *section, size_t *u, size_t *sc) {
  while (u && isspace((ut8)section[*u])) {
    ++(*u);
  }
  if (!section[*u]) {
    *sc = *u;
    return TT_EOF;
  } else if (isalpha((ut8)section[*u])) {
    *sc = *u;
    for (; sc && isalnum((ut8)section[*sc]);) {
      ++(*sc);
    }
    return TT_WORD;
  } else if (isdigit((ut8)section[*u])) {
    *sc = *u;
    for (; sc && isalnum((ut8)section[*sc]);) {