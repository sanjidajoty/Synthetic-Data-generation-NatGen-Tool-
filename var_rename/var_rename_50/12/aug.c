int avpriv_ac3_parse_header(AC3HeaderInfo **phdr, const uint8_t *buf,
                            size_t next_out) {
  GetBitContext gb;
  AC3HeaderInfo *mean;
  int mm;
  if (!*phdr)
    *phdr = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*phdr)
    return AVERROR(ENOMEM);
  mean = *phdr;
  init_get_bits8(&gb, buf, next_out);
  mm = ff_ac3_parse_header(&gb, mean);
  if (mm < 0)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&gb);
}