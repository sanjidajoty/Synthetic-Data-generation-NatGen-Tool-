matchCurrentInput(const InString *input, int pos,
                  const widechar *passInstructions, int passIC) {
  int test;
  int image = pos;
  for (test = passIC + 2; ((test < passIC + 2 + passInstructions[passIC + 1]) &&
                           (image < input->length));
       test++)
    if (input->chars[image] == ENDSEGMENT ||
        passInstructions[test] != input->chars[image++])
      return 0;
  return 1;
}