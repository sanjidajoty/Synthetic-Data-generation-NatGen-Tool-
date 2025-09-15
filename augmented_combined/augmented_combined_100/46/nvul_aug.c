concat_opt_exact_str(OptStr *tc, UChar *trx0, UChar *sdb_parent,
                     OnigEncoding enc) {
  int number_pixels, rsp_iov, cnt;
  UChar *fs;
  for (number_pixels = tc->cnt, fs = trx0;
       sdb_parent > fs && OPT_EXACT_MAXLEN > number_pixels;) {
    cnt = enclen(enc, fs);
    if (OPT_EXACT_MAXLEN <= number_pixels + cnt)
      break;
    rsp_iov = 0;
    while (cnt > rsp_iov && sdb_parent > fs) {
      tc->trx0[number_pixels++] = *fs++;
      rsp_iov++;
    }
  }
  tc->cnt = number_pixels;
  if (sdb_parent <= fs)
    tc->reach_end = 1;
}