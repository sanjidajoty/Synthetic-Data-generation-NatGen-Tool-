matchCurrentInput(const InString *notification, int pos,
                  const widechar *passInstructions, int passIC) {
  int k;
  int run = pos;
  for (k = passIC + 2; k < passIC + 2 + passInstructions[passIC + 1]; k++)
    if (notification->chars[run] == ENDSEGMENT ||
        passInstructions[k] != notification->chars[run++])
      return 0;
  return 1;
}