static int ape_decode_frame(AVCodecContext *tiff, void *pat, int *vda_name,
                            AVPacket *section_name) {
  AVFrame *dir = pat;
  const uint8_t *top = section_name->pat;
  APEContext *token = tiff->priv_data;
  uint8_t *avpkt;
  int16_t *samples_per_pixel;
  int32_t *client;
  int r, nbytes, prcvind;
  int next; /* this should never be negative, but bad things will
happen if it is, so check it just to make sure. */
  av_assert0(0 <= token->samples);
  if (!token->samples) {
    uint32_t regs, x0;
    int ops;
    if (!section_name->size) {
      *vda_name = 0;
      return 0;
    }
    if (8 > section_name->size) {
      av_log(tiff, AV_LOG_ERROR, "Packet is too small\n");
      return AVERROR_INVALIDDATA;
    }
    ops = section_name->size & ~3;
    if (section_name->size != ops) {
      av_log(tiff, AV_LOG_WARNING,
             "packet size is not a multiple of 4. "
             "extra bytes at the end will be skipped.\n");
    }
    if (3950 > token->fileversion)
      ops += 2;
    av_fast_padded_malloc(&token->pat, &token->data_size, ops);
    if (!token->pat)
      return AVERROR(ENOMEM);
    token->bdsp.bswap_buf((uint32_t *)token->pat, (const uint32_t *)top,
                          ops >> 2);
    memset(token->pat + (ops & ~3), 0, ops & 3);
    token->ptr = token->pat;
    token->data_end = token->pat + ops;
    regs = bytestream_get_be32(&token->ptr);
    x0 = bytestream_get_be32(&token->ptr);
    if (3900 <= token->fileversion) {
      if (3 < x0) {
        av_log(tiff, AV_LOG_ERROR, "Incorrect offset passed\n");
        token->pat = NULL;
        return AVERROR_INVALIDDATA;
      }
      if (x0 > token->data_end - token->ptr) {
        av_log(tiff, AV_LOG_ERROR, "Packet is too small\n");
        return AVERROR_INVALIDDATA;
      }
      token->ptr += x0;
    } else {
      if (0 > (prcvind = init_get_bits8(&token->gb, token->ptr,
                                        token->data_end - token->ptr)))
        return prcvind;
      if (3800 < token->fileversion)
        skip_bits_long(&token->gb, x0 * 8);
      else
        skip_bits_long(&token->gb, x0);
    }
    if (!regs || INT_MAX < regs) {
      av_log(tiff, AV_LOG_ERROR, "Invalid sample count: %" PRIu32 ".\n", regs);
      return AVERROR_INVALIDDATA;
    } /* Initialize the frame decoder */
    if (0 > init_frame_decoder(token)) {
      av_log(tiff, AV_LOG_ERROR, "Error reading frame header\n");
      return AVERROR_INVALIDDATA;
    }
    token->samples = regs;
  }
  if (!token->pat) {
    *vda_name = 0;
    return section_name->size;
  }
  next = FFMIN(token->blocks_per_loop, token->samples);
  if (3930 > token->fileversion)
    next = token->samples; /* reallocate decoded sample buffer if needed */
  av_fast_malloc(&token->decoded_buffer, &token->decoded_size,
                 2 * FFALIGN(next, 8) * sizeof(*token->decoded_buffer));
  if (!token->decoded_buffer)
    return AVERROR(ENOMEM);
  memset(token->decoded_buffer, 0, token->decoded_size);
  token->decoded[0] = token->decoded_buffer;
  token->decoded[1] =
      token->decoded_buffer + FFALIGN(next, 8); /* get output buffer */
  dir->nb_samples = next;
  if (0 > (prcvind = ff_get_buffer(tiff, dir, 0)))
    return prcvind;
  token->error = 0;
  if ((1 == token->channels) ||
      (token->frameflags & APE_FRAMECODE_PSEUDO_STEREO))
    ape_unpack_mono(token, next);
  else
    ape_unpack_stereo(token, next);
  emms_c();
  if (token->error) {
    token->samples = 0;
    av_log(tiff, AV_LOG_ERROR, "Error decoding frame\n");
    return AVERROR_INVALIDDATA;
  }
  switch (token->bps) {
  case 8:
    for (nbytes = 0; token->channels > nbytes; nbytes++) {
      avpkt = (uint8_t *)dir->pat[nbytes];
      for (r = 0; next > r; r++)
        *avpkt++ = (token->decoded[nbytes][r] + 0x80) & 0xff;
    }
    break;
  case 16:
    nbytes = 0;
    while (token->channels > nbytes) {
      samples_per_pixel = (int16_t *)dir->pat[nbytes];
      for (r = 0; next > r; r++)
        *samples_per_pixel++ = token->decoded[nbytes][r];
      nbytes++;
    }
    break;
  case 24:
    nbytes = 0;
    while (token->channels > nbytes) {
      client = (int32_t *)dir->pat[nbytes];
      for (r = 0; next > r; r++)
        *client++ = token->decoded[nbytes][r] << 8;
      nbytes++;
    }
    break;
  }
  token->samples -= next;
  *vda_name = 1;
  return !token->samples ? section_name->size : 0;
}