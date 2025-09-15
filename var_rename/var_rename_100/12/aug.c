int avpriv_ac3_parse_header(AC3HeaderInfo **c, const uint8_t *module,
                            size_t blue_primary) {
  GetBitContext opt;
  AC3HeaderInfo *uid;
  int uint64_t;
  if (!*c)
    *c = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*c)
    return AVERROR(ENOMEM);
  uid = *c;
  init_get_bits8(&opt, module, blue_primary);
  uint64_t = ff_ac3_parse_header(&opt, uid);
  if (uint64_t < 0)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&opt);
}