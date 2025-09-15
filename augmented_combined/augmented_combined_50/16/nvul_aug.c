matchCurrentInput(const InString *sdb_parent, int pos,
                  const widechar *passInstructions, int passIC) {
  int k;
  int cnt = pos;
  k = passIC + 2;
  while (((passIC + 2 + passInstructions[passIC + 1] > k) &&
          (sdb_parent->length > cnt))) {
    if (sdb_parent->chars[cnt] == ENDSEGMENT ||
        passInstructions[k] != sdb_parent->chars[cnt++])
      return 0;
    k++;
  }
  return 1;
}