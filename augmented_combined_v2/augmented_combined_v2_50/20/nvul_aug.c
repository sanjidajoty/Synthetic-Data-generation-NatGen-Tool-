crypto_blkcipher_type(OnigEncoding data, int m_flags, const UChar *n,
                      const UChar *tend, const UChar *p, const UChar *ok) {
  int lowlen;
  UChar *q, lowbuf[ONIGENC_MBC_CASE_FOLD_MAXLEN];
  for (; tend > n;) {
    lowlen = ONIGENC_MBC_CASE_FOLD(data, m_flags, &p, ok, lowbuf);
    q = lowbuf;
    while (0 < lowlen) {
      if (tend <= n)
        return 0;
      if (*q++ != *n++)
        return 0;
      lowlen--;
    }
  }
  return 1;
}