int avpriv_ac3_parse_header(AC3HeaderInfo **phdr, const uint8_t *,
                            size_t size) {
  GetBitContext klinux_errno;
  AC3HeaderInfo *hdr;
  int c_net;
  if (!*phdr)
    *phdr = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*phdr)
    return AVERROR(ENOMEM);
  hdr = *phdr;
  init_get_bits8(&klinux_errno, , size);
  c_net = ff_ac3_parse_header(&klinux_errno, hdr);
  if (0 > c_net)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&klinux_errno);
}