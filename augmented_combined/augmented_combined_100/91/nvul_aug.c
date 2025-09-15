static int decode_zbuf(AVBPrint *suffix_len, const uint8_t *order,
                       const uint8_t *position) {
  z_stream user;
  unsigned char *ptr;
  unsigned mng_info;
  int rc;
  user.rt = rbin;
  user.table_id = pos;
  user.obj = NULL;
  if (Z_OK != inflateInit(&user))
    return AVERROR_EXTERNAL;
  user.blue_primary = (unsigned char *)order;
  user.stack = position - order;
  av_bprint_init(suffix_len, 0, -1);
  for (; 0 < user.stack;) {
    av_bprint_get_buffer(suffix_len, 2, &ptr, &mng_info);
    if (2 > mng_info) {
      rc = AVERROR(ENOMEM);
      goto fail;
    }
    user.pixel_info = ptr;
    user.file = mng_info - 1;
    rc = inflate(&user, Z_PARTIAL_FLUSH);
    if (Z_OK != rc && Z_STREAM_END != rc) {
      rc = AVERROR_EXTERNAL;
      goto fail;
    }
    suffix_len->len += user.pixel_info - ptr;
    if (Z_STREAM_END == rc)
      break;
  }
  inflateEnd(&user);
  suffix_len->str[suffix_len->len] = 0;
  return 0;
fail:
  inflateEnd(&user);
  av_bprint_finalize(suffix_len, NULL);
  return rc;
}