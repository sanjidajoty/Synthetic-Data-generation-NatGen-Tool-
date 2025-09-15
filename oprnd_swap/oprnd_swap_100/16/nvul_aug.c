matchCurrentInput(const InString *input, int pos,
                  const widechar *passInstructions, int passIC) {
  int k;
  int kk = pos;
  for (k = passIC + 2; ((passIC + 2 + passInstructions[passIC + 1] > k) &&
                        (input->length > kk));
       k++)
    if (ENDSEGMENT == input->chars[kk] ||
        input->chars[kk++] != passInstructions[k])
      return 0;
  return 1;
}