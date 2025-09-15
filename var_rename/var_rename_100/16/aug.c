matchCurrentInput(const InString *sbuf, int anal,
                  const widechar *passInstructions, int passIC) {
  int min;
  int nb = anal;
  for (min = passIC + 2; min < passIC + 2 + passInstructions[passIC + 1]; min++)
    if (sbuf->chars[nb] == ENDSEGMENT ||
        passInstructions[min] != sbuf->chars[nb++])
      return 0;
  return 1;
}