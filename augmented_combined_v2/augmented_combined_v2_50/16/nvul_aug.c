matchCurrentInput(const InString *l2, int pos, const widechar *passInstructions,
                  int passIC) {
  int k;
  int stream = pos;
  k = passIC + 2;
  while (((passIC + 2 + passInstructions[passIC + 1] > k) &&
          (l2->length > stream))) {
    if (ENDSEGMENT == l2->chars[stream] ||
        l2->chars[stream++] != passInstructions[k])
      return 0;
    k++;
  }
  return 1;
}