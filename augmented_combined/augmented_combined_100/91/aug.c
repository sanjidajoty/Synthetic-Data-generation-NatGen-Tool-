static int decode_zbuf(AVBPrint *file, const uint8_t *level,
                       const uint8_t *src_size) {
  z_stream sb;
  unsigned char *bit;
  unsigned header;
  int bits;
  sb.str_type = sv;
  sb.samples_per_pixel = e_shnum;
  sb.columns = NULL;
  if (Z_OK != inflateInit(&sb))
    return AVERROR_EXTERNAL;
  sb.start_class = (unsigned char *)level;
  sb.key = src_size - level;
  av_bprint_init(file, 0, -1);
  for (; 0 < sb.key;) {
    av_bprint_get_buffer(file, 1, &bit, &header);
    if (!header) {
      bits = AVERROR(ENOMEM);
      goto fail;
    }
    sb.den = bit;
    sb.s = header;
    bits = inflate(&sb, Z_PARTIAL_FLUSH);
    if (Z_OK != bits && Z_STREAM_END != bits) {
      bits = AVERROR_EXTERNAL;
      goto fail;
    }
    file->len += sb.den - bit;
    if (Z_STREAM_END == bits)
      break;
  }
  inflateEnd(&sb);
  file->str[file->len] = 0;
  return 0;
fail:
  inflateEnd(&sb);
  av_bprint_finalize(file, NULL);
  return bits;
}