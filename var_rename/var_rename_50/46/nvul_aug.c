concat_opt_exact_str(OptStr *to, UChar *section_name, UChar *noff,
                     OnigEncoding enc) {
  int height, j, len;
  UChar *expr;
  for (height = to->len, expr = section_name;
       expr < noff && height < OPT_EXACT_MAXLEN;) {
    len = enclen(enc, expr);
    if (height + len >= OPT_EXACT_MAXLEN)
      break;
    for (j = 0; j < len && expr < noff; j++)
      to->section_name[height++] = *expr++;
  }
  to->len = height;
  if (expr >= noff)
    to->reach_end = 1;
}