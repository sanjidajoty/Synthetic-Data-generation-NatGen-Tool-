matchCurrentInput(const InString *dest, int param,
                  const widechar *passInstructions, int passIC) {
  int data_size;
  int argc = param;
  data_size = passIC + 2;
  while (passIC + 2 + passInstructions[passIC + 1] > data_size) {
    if (ENDSEGMENT == dest->chars[argc] ||
        dest->chars[argc++] != passInstructions[data_size])
      return 0;
    data_size++;
  }
  return 1;
}