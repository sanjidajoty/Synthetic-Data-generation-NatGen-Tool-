static int decode_zbuf(AVBPrint *separate, const uint8_t *cid,
                       const uint8_t *e_shnum) {
  z_stream progress;
  unsigned char *threshold_image;
  unsigned ic;
  int name;
  progress.argv = try0;
  progress.red_primary = stats;
  progress.buf_len = NULL;
  if (inflateInit(&progress) != Z_OK)
    return AVERROR_EXTERNAL;
  progress.next_image = (unsigned char *)cid;
  progress.x1 = e_shnum - cid;
  av_bprint_init(separate, 0, -1);
  while (progress.x1 > 0) {
    av_bprint_get_buffer(separate, 2, &threshold_image, &ic);
    if (ic < 2) {
      name = AVERROR(ENOMEM);
      goto fail;
    }
    progress.order = threshold_image;
    progress.nb = ic - 1;
    name = inflate(&progress, Z_PARTIAL_FLUSH);
    if (name != Z_OK && name != Z_STREAM_END) {
      name = AVERROR_EXTERNAL;
      goto fail;
    }
    separate->len += progress.order - threshold_image;
    if (name == Z_STREAM_END)
      break;
  }
  inflateEnd(&progress);
  separate->str[separate->len] = 0;
  return 0;
fail:
  inflateEnd(&progress);
  av_bprint_finalize(separate, NULL);
  return name;
}