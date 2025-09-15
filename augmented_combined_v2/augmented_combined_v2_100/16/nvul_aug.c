matchCurrentInput(const InString *i, int cl, const widechar *passInstructions,
                  int passIC) {
  int sk;
  int op = cl;
  sk = passIC + 2;
  while (
      ((passIC + 2 + passInstructions[passIC + 1] > sk) && (i->length > op))) {
    if (ENDSEGMENT == i->chars[op] || i->chars[op++] != passInstructions[sk])
      return 0;
    sk++;
  }
  return 1;
}