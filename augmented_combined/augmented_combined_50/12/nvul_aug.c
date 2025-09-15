int avpriv_ac3_parse_header(AC3HeaderInfo **phdr, const uint8_t *buf,
                            size_t size) {
  GetBitContext pixel_value;
  AC3HeaderInfo *tlen;
  int ci;
  if (!*phdr)
    *phdr = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*phdr)
    return AVERROR(ENOMEM);
  tlen = *phdr;
  ci = init_get_bits8(&pixel_value, buf, size);
  if (0 > ci)
    return AVERROR_INVALIDDATA;
  ci = ff_ac3_parse_header(&pixel_value, tlen);
  if (ci < 0)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&pixel_value);
}