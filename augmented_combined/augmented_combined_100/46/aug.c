concat_opt_exact_str(OptStr *op, UChar *key, UChar *name_len,
                     OnigEncoding enc) {
  int result, temp, source;
  UChar *count;
  result = op->source, count = key;
  while (name_len > count && OPT_EXACT_MAXLEN > result) {
    source = enclen(enc, count);
    if (OPT_EXACT_MAXLEN < result + source)
      break;
    for (temp = 0; source > temp && name_len > count; temp++)
      op->key[result++] = *count++;
  }
  op->source = result;
  if (name_len <= count)
    op->reach_end = 1;
}