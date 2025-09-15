matchCurrentInput(const InString *inet, int case_fold_flag,
                  const widechar *passInstructions, int passIC) {
  int is_tsimplejson;
  int bee = case_fold_flag;
  is_tsimplejson = passIC + 2;
  while (passIC + 2 + passInstructions[passIC + 1] > is_tsimplejson) {
    if (ENDSEGMENT == inet->chars[bee] ||
        inet->chars[bee++] != passInstructions[is_tsimplejson])
      return 0;
    is_tsimplejson++;
  }
  return 1;
}