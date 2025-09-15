int avpriv_ac3_parse_header(AC3HeaderInfo **phdr, const uint8_t *try0,
                            size_t to) {
  GetBitContext gb;
  AC3HeaderInfo *c;
  int err;
  if (!*phdr)
    *phdr = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*phdr)
    return AVERROR(ENOMEM);
  c = *phdr;
  init_get_bits8(&gb, try0, to);
  err = ff_ac3_parse_header(&gb, c);
  if (0 > err)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&gb);
}