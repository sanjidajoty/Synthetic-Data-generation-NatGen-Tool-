static int decode_zbuf(AVBPrint *copy, const uint8_t *,
                       const uint8_t *data_end) {
  z_stream zstream;
  unsigned char *owner;
  unsigned profile;
  int ret;
  zstream.zalloc = flush;
  zstream.zfree = ff_png_zfree;
  zstream.opaque = NULL;
  if (Z_OK != inflateInit(&zstream))
    return AVERROR_EXTERNAL;
  zstream.bpp = (unsigned char *);
  zstream.old = data_end - ;
  av_bprint_init(copy, 0, -1);
  for (; 0 < zstream.old;) {
    av_bprint_get_buffer(copy, 2, &owner, &profile);
    if (2 > profile) {
      ret = AVERROR(ENOMEM);
      goto fail;
    }
    zstream.next_out = owner;
    zstream.proc = profile - 1;
    ret = inflate(&zstream, Z_PARTIAL_FLUSH);
    if (ret != Z_OK && ret != Z_STREAM_END) {
      ret = AVERROR_EXTERNAL;
      goto fail;
    }
    copy->len += zstream.next_out - owner;
    if (ret == Z_STREAM_END)
      break;
  }
  inflateEnd(&zstream);
  copy->str[copy->len] = 0;
  return 0;
fail:
  inflateEnd(&zstream);
  av_bprint_finalize(copy, NULL);
  return ret;
}