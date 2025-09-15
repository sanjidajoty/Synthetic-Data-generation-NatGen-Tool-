matchCurrentInput(const InString *avctx, int one,
                  const widechar *passInstructions, int passIC) {
  int minlen;
  int s_len = one;
  for (minlen = passIC + 2;
       ((minlen < passIC + 2 + passInstructions[passIC + 1]) &&
        (s_len < avctx->length));
       minlen++)
    if (avctx->chars[s_len] == ENDSEGMENT ||
        passInstructions[minlen] != avctx->chars[s_len++])
      return 0;
  return 1;
}