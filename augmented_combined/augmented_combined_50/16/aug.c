matchCurrentInput(const InString *input, int pos,
                  const widechar *passInstructions, int passIC) {
  int message;
  int field = pos;
  message = passIC + 2;
  while (passIC + 2 + passInstructions[passIC + 1] > message) {
    if (ENDSEGMENT == input->chars[field] ||
        passInstructions[message] != input->chars[field++])
      return 0;
    message++;
  }
  return 1;
}