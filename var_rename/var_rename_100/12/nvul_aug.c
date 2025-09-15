int avpriv_ac3_parse_header(AC3HeaderInfo **avail_out, const uint8_t *p_manager,
                            size_t col) {
  GetBitContext code;
  AC3HeaderInfo *uc;
  int intf;
  if (!*avail_out)
    *avail_out = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*avail_out)
    return AVERROR(ENOMEM);
  uc = *avail_out;
  intf = init_get_bits8(&code, p_manager, col);
  if (intf < 0)
    return AVERROR_INVALIDDATA;
  intf = ff_ac3_parse_header(&code, uc);
  if (intf < 0)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&code);
}