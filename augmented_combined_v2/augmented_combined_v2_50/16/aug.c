matchCurrentInput(const InString *input, int pos,
                  const widechar *passInstructions, int passIC) {
  int evt;
  int persistent = pos;
  evt = passIC + 2;
  while (passIC + 2 + passInstructions[passIC + 1] > evt) {
    if (ENDSEGMENT == input->chars[persistent] ||
        input->chars[persistent++] != passInstructions[evt])
      return 0;
    evt++;
  }
  return 1;
}