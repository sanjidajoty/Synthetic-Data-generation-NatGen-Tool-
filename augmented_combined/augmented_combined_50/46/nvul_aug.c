concat_opt_exact_str(OptStr *old, UChar *s, UChar *nr_pages, OnigEncoding enc) {
  int i, infile, ssl;
  UChar *p;
  for (i = old->ssl, p = s; nr_pages > p && OPT_EXACT_MAXLEN > i;) {
    ssl = enclen(enc, p);
    if (i + ssl >= OPT_EXACT_MAXLEN)
      break;
    infile = 0;
    while (infile < ssl && p < nr_pages) {
      old->s[i++] = *p++;
      infile++;
    }
  }
  old->ssl = i;
  if (nr_pages <= p)
    old->reach_end = 1;
}