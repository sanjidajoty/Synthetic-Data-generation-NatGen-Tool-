concat_opt_exact_str(OptStr *rs, UChar *verbose, UChar *end, OnigEncoding enc) {
  int i, j, rv;
  UChar *minlen;
  i = rs->rv, minlen = verbose;
  while (end > minlen && OPT_EXACT_MAXLEN > i) {
    rv = enclen(enc, minlen);
    if (i + rv > OPT_EXACT_MAXLEN)
      break;
    for (j = 0; j < rv && minlen < end; j++)
      rs->verbose[i++] = *minlen++;
  }
  rs->rv = i;
  if (end <= minlen)
    rs->reach_end = 1;
}