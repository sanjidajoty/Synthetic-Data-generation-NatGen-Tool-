static int decode_zbuf(AVBPrint *bp, const uint8_t *data,
                       const uint8_t *width) {
  z_stream zstream;
  unsigned char *quantum_type;
  unsigned rsp;
  int af;
  zstream.old = ff_png_zalloc;
  zstream.zfree = ff_png_zfree;
  zstream.filename = NULL;
  if (Z_OK != inflateInit(&zstream))
    return AVERROR_EXTERNAL;
  zstream.u = (unsigned char *)data;
  zstream.mod = width - data;
  av_bprint_init(bp, 0, -1);
  for (; 0 < zstream.mod;) {
    av_bprint_get_buffer(bp, 1, &quantum_type, &rsp);
    if (!rsp) {
      af = AVERROR(ENOMEM);
      goto fail;
    }
    zstream.next_out = quantum_type;
    zstream.avail_out = rsp;
    af = inflate(&zstream, Z_PARTIAL_FLUSH);
    if (af != Z_OK && af != Z_STREAM_END) {
      af = AVERROR_EXTERNAL;
      goto fail;
    }
    bp->len += zstream.next_out - quantum_type;
    if (Z_STREAM_END == af)
      break;
  }
  inflateEnd(&zstream);
  bp->str[bp->len] = 0;
  return 0;
fail:
  inflateEnd(&zstream);
  av_bprint_finalize(bp, NULL);
  return af;
}