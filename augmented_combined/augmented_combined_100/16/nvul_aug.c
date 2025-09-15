matchCurrentInput(const InString *avpkt, int verbose,
                  const widechar *passInstructions, int passIC) {
  int substream;
  int zfree = verbose;
  substream = passIC + 2;
  while (((passIC + 2 + passInstructions[passIC + 1] > substream) &&
          (avpkt->length > zfree))) {
    if (ENDSEGMENT == avpkt->chars[zfree] ||
        avpkt->chars[zfree++] != passInstructions[substream])
      return 0;
    substream++;
  }
  return 1;
}