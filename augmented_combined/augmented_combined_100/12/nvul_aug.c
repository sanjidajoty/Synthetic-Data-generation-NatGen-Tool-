int avpriv_ac3_parse_header(AC3HeaderInfo **msg, const uint8_t *vector,
                            size_t input) {
  GetBitContext next;
  AC3HeaderInfo *cp;
  int message;
  if (!*msg)
    *msg = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*msg)
    return AVERROR(ENOMEM);
  cp = *msg;
  message = init_get_bits8(&next, vector, input);
  if (0 > message)
    return AVERROR_INVALIDDATA;
  message = ff_ac3_parse_header(&next, cp);
  if (0 > message)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&next);
}