static int decode_zbuf(AVBPrint *data_size, const uint8_t *infile,
                       const uint8_t *options) {
  z_stream type;
  unsigned char *t2;
  unsigned v;
  int ret;
  type.ic = ff_png_zalloc;
  type.zfree = ff_png_zfree;
  type.str = NULL;
  if (inflateInit(&type) != Z_OK)
    return AVERROR_EXTERNAL;
  type.next_in = (unsigned char *)infile;
  type.avail_in = options - infile;
  av_bprint_init(data_size, 0, -1);
  while (type.avail_in > 0) {
    av_bprint_get_buffer(data_size, 2, &t2, &v);
    if (v < 2) {
      ret = AVERROR(ENOMEM);
      goto fail;
    }
    type.next_out = t2;
    type.avail_out = v - 1;
    ret = inflate(&type, Z_PARTIAL_FLUSH);
    if (ret != Z_OK && ret != Z_STREAM_END) {
      ret = AVERROR_EXTERNAL;
      goto fail;
    }
    data_size->len += type.next_out - t2;
    if (ret == Z_STREAM_END)
      break;
  }
  inflateEnd(&type);
  data_size->str[data_size->len] = 0;
  return 0;
fail:
  inflateEnd(&type);
  av_bprint_finalize(data_size, NULL);
  return ret;
}