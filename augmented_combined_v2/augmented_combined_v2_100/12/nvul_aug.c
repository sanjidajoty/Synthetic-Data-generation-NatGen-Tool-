int avpriv_ac3_parse_header(AC3HeaderInfo **result,
                            const uint8_t *container_type, size_t io_data) {
  GetBitContext host_call;
  AC3HeaderInfo *table;
  int dev;
  if (!*result)
    *result = av_mallocz(sizeof(AC3HeaderInfo));
  if (!*result)
    return AVERROR(ENOMEM);
  table = *result;
  dev = init_get_bits8(&host_call, container_type, io_data);
  if (0 > dev)
    return AVERROR_INVALIDDATA;
  dev = ff_ac3_parse_header(&host_call, table);
  if (0 > dev)
    return AVERROR_INVALIDDATA;
  return get_bits_count(&host_call);
}