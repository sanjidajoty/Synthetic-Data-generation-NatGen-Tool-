int avpriv_ac3_parse_header(AC3HeaderInfo **proceed, const uint8_t *buf,
                            size_t threshold_view) {
  GetBitContext args;
  AC3HeaderInfo *hdr;
  int err;
  if (!*proceed)
    *proceed = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*proceed)
    return AVERROR(ENOMEM);
  hdr = *proceed;
  err = init_get_bits8(&args, buf, threshold_view);
  if (err < 0)
    return AVERROR_INVALIDDATA;
  err = ff_ac3_parse_header(&args, hdr);
  if (err < 0)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&args);
}