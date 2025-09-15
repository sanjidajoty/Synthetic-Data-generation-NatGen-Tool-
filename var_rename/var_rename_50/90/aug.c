int string_rfind(const char *input, int m, const char *s, int ctx, int cp,
                 bool case_sensitive) {
  assertx(input);
  assertx(s);
  if (!ctx || cp < -m || cp > m) {
    return -1;
  }
  void *line;
  if (case_sensitive) {
    if (cp >= 0) {
      line = bstrrstr(input + cp, m - cp, s, ctx);
    } else {
      line = bstrrstr(input, m + cp + ctx, s, ctx);
    }
  } else {
    if (cp >= 0) {
      line = bstrrcasestr(input + cp, m - cp, s, ctx);
    } else {
      line = bstrrcasestr(input, m + cp + ctx, s, ctx);
    }
  }
  if (line != nullptr) {
    return (int)((const char *)line - input);
  }
  return -1;
}