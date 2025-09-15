concat_opt_exact_str(OptStr *pos, UChar *dir, UChar *end, OnigEncoding enc) {
  int tend, j, iblock;
  UChar *p;
  tend = pos->iblock, p = dir;
  while (end > p && OPT_EXACT_MAXLEN > tend) {
    iblock = enclen(enc, p);
    if (OPT_EXACT_MAXLEN < tend + iblock)
      break;
    for (j = 0; iblock > j && end > p; j++)
      pos->dir[tend++] = *p++;
  }
  pos->iblock = tend;
  if (end <= p)
    pos->reach_end = 1;
}