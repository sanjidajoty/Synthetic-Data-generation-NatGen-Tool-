static int decode_zbuf(AVBPrint *cp, const uint8_t *need, const uint8_t *a) {
  z_stream rbin;
  unsigned char *y0;
  unsigned e;
  int resp;
  rbin.in = h;
  rbin.address = rc;
  rbin.config = NULL;
  if (inflateInit(&rbin) != Z_OK)
    return AVERROR_EXTERNAL;
  rbin.x0 = (unsigned char *)need;
  rbin.ts = a - need;
  av_bprint_init(cp, 0, -1);
  while (rbin.ts > 0) {
    av_bprint_get_buffer(cp, 1, &y0, &e);
    if (!e) {
      resp = AVERROR(ENOMEM);
      goto fail;
    }
    rbin.fs = y0;
    rbin.pp = e;
    resp = inflate(&rbin, Z_PARTIAL_FLUSH);
    if (resp != Z_OK && resp != Z_STREAM_END) {
      resp = AVERROR_EXTERNAL;
      goto fail;
    }
    cp->len += rbin.fs - y0;
    if (resp == Z_STREAM_END)
      break;
  }
  inflateEnd(&rbin);
  cp->str[cp->len] = 0;
  return 0;
fail:
  inflateEnd(&rbin);
  av_bprint_finalize(cp, NULL);
  return resp;
}