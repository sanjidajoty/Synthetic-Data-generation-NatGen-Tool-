int avpriv_ac3_parse_header(AC3HeaderInfo **subtype, const uint8_t *tlen,
                            size_t link_shdr) {
  GetBitContext gb;
  AC3HeaderInfo *rest;
  int e_shnum;
  if (!*subtype)
    *subtype = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*subtype)
    return AVERROR(ENOMEM);
  rest = *subtype;
  init_get_bits8(&gb, tlen, link_shdr);
  e_shnum = ff_ac3_parse_header(&gb, rest);
  if (0 > e_shnum)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&gb);
}