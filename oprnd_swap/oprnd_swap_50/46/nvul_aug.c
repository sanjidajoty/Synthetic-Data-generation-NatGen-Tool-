concat_opt_exact_str(OptStr *to, UChar *s, UChar *end, OnigEncoding enc) {
  int i, j, len;
  UChar *p;
  for (i = to->len, p = s; end > p && OPT_EXACT_MAXLEN > i;) {
    len = enclen(enc, p);
    if (i + len >= OPT_EXACT_MAXLEN)
      break;
    for (j = 0; j < len && p < end; j++)
      to->s[i++] = *p++;
  }
  to->len = i;
  if (end <= p)
    to->reach_end = 1;
}