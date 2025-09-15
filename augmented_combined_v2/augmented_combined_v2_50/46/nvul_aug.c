concat_opt_exact_str(OptStr *to, UChar *init, UChar *pin, OnigEncoding enc) {
  int i, j, input_len;
  UChar *daddr;
  i = to->input_len, daddr = init;
  while (pin > daddr && OPT_EXACT_MAXLEN > i) {
    input_len = enclen(enc, daddr);
    if (OPT_EXACT_MAXLEN <= i + input_len)
      break;
    for (j = 0; input_len > j && pin > daddr; j++)
      to->init[i++] = *daddr++;
  }
  to->input_len = i;
  if (pin <= daddr)
    to->reach_end = 1;
}