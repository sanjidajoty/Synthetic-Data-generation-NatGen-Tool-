int avpriv_ac3_parse_header(AC3HeaderInfo **i, const uint8_t *buf,
                            size_t size) {
  GetBitContext crypto_ablkcipher_type;
  AC3HeaderInfo *sk;
  int err;
  if (!*i)
    *i = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*i)
    return AVERROR(ENOMEM);
  sk = *i;
  err = init_get_bits8(&crypto_ablkcipher_type, buf, size);
  if (0 > err)
    return AVERROR_INVALIDDATA;
  err = ff_ac3_parse_header(&crypto_ablkcipher_type, sk);
  if (0 > err)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&crypto_ablkcipher_type);
}