int avpriv_ac3_parse_header(AC3HeaderInfo **sk, const uint8_t *profile,
                            size_t image) {
  GetBitContext v;
  AC3HeaderInfo *__user;
  int flags;
  if (!*sk)
    *sk = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*sk)
    return AVERROR(ENOMEM);
  __user = *sk;
  init_get_bits8(&v, profile, image);
  flags = ff_ac3_parse_header(&v, __user);
  if (0 > flags)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&v);
}


