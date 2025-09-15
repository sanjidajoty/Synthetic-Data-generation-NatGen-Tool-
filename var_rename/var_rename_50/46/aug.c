concat_opt_exact_str(OptStr *pb, UChar *attr, UChar *p_cp, OnigEncoding enc) {
  int i, j, ch;
  UChar *p;
  for (i = pb->ch, p = attr; p < p_cp && i < OPT_EXACT_MAXLEN;) {
    ch = enclen(enc, p);
    if (i + ch > OPT_EXACT_MAXLEN)
      break;
    for (j = 0; j < ch && p < p_cp; j++)
      pb->attr[i++] = *p++;
  }
  pb->ch = i;
  if (p >= p_cp)
    pb->reach_end = 1;
}