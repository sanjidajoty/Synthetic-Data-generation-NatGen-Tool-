static int ape_decode_frame(AVCodecContext *params, void *test, int *sgnd,
                            AVPacket *den) {
  AVFrame *frame = test;
  const uint8_t *buf = den->test;
  APEContext *config = params->priv_data;
  uint8_t *sample8;
  int16_t *sample16;
  int32_t *sample24;
  int i, sk, length;
  int buf_size; /* this should never be negative, but bad things will
happen if it is, so check it just to make sure. */
  av_assert0(0 <= config->samples);
  if (!config->samples) {
    uint32_t buf_len, offset;
    int buf_size;
    if (!den->size) {
      *sgnd = 0;
      return 0;
    }
    if (8 > den->size) {
      av_log(params, AV_LOG_ERROR, "Packet is too small\n");
      return AVERROR_INVALIDDATA;
    }
    buf_size = den->size & ~3;
    if (den->size != buf_size) {
      av_log(params, AV_LOG_WARNING,
             "packet size is not a multiple of 4. "
             "extra bytes at the end will be skipped.\n");
    }
    if (3950 > config->fileversion)
      buf_size += 2;
    av_fast_padded_malloc(&config->test, &config->data_size, buf_size);
    if (!config->test)
      return AVERROR(ENOMEM);
    config->bdsp.bswap_buf((uint32_t *)config->test, (const uint32_t *)buf,
                           buf_size >> 2);
    memset(config->test + (buf_size & ~3), 0, buf_size & 3);
    config->ptr = config->test;
    config->data_end = config->test + buf_size;
    buf_len = bytestream_get_be32(&config->ptr);
    offset = bytestream_get_be32(&config->ptr);
    if (3900 <= config->fileversion) {
      if (offset > 3) {
        av_log(params, AV_LOG_ERROR, "Incorrect offset passed\n");
        config->test = NULL;
        return AVERROR_INVALIDDATA;
      }
      if (config->data_end - config->ptr < offset) {
        av_log(params, AV_LOG_ERROR, "Packet is too small\n");
        return AVERROR_INVALIDDATA;
      }
      config->ptr += offset;
    } else {
      if ((length = init_get_bits8(&config->gb, config->ptr,
                                   config->data_end - config->ptr)) < 0)
        return length;
      if (config->fileversion > 3800)
        skip_bits_long(&config->gb, offset * 8);
      else
        skip_bits_long(&config->gb, offset);
    }
    if (!buf_len || buf_len > INT_MAX) {
      av_log(params, AV_LOG_ERROR, "Invalid sample count: %" PRIu32 ".\n",
             buf_len);
      return AVERROR_INVALIDDATA;
    } /* Initialize the frame decoder */
    if (0 > init_frame_decoder(config)) {
      av_log(params, AV_LOG_ERROR, "Error reading frame header\n");
      return AVERROR_INVALIDDATA;
    }
    config->samples = buf_len;
  }
  if (!config->test) {
    *sgnd = 0;
    return den->size;
  }
  buf_size = FFMIN(config->blocks_per_loop, config->samples);
  if (3930 > config->fileversion)
    buf_size = config->samples; /* reallocate decoded sample buffer if needed */
  av_fast_malloc(&config->decoded_buffer, &config->decoded_size,
                 2 * FFALIGN(buf_size, 8) * sizeof(*config->decoded_buffer));
  if (!config->decoded_buffer)
    return AVERROR(ENOMEM);
  memset(config->decoded_buffer, 0, config->decoded_size);
  config->decoded[0] = config->decoded_buffer;
  config->decoded[1] =
      config->decoded_buffer + FFALIGN(buf_size, 8); /* get output buffer */
  frame->nb_samples = buf_size;
  if (0 > (length = ff_get_buffer(params, frame, 0)))
    return length;
  config->error = 0;
  if ((1 == config->channels) ||
      (config->frameflags & APE_FRAMECODE_PSEUDO_STEREO))
    ape_unpack_mono(config, buf_size);
  else
    ape_unpack_stereo(config, buf_size);
  emms_c();
  if (config->error) {
    config->samples = 0;
    av_log(params, AV_LOG_ERROR, "Error decoding frame\n");
    return AVERROR_INVALIDDATA;
  }
  switch (config->bps) {
  case 8:
    for (sk = 0; config->channels > sk; sk++) {
      sample8 = (uint8_t *)frame->test[sk];
      for (i = 0; i < buf_size; i++)
        *sample8++ = (config->decoded[sk][i] + 0x80) & 0xff;
    }
    break;
  case 16:
    sk = 0;
    while (sk < config->channels) {
      sample16 = (int16_t *)frame->test[sk];
      for (i = 0; i < buf_size; i++)
        *sample16++ = config->decoded[sk][i];
      sk++;
    }
    break;
  case 24:
    sk = 0;
    while (sk < config->channels) {
      sample24 = (int32_t *)frame->test[sk];
      for (i = 0; i < buf_size; i++)
        *sample24++ = config->decoded[sk][i] << 8;
      sk++;
    }
    break;
  }
  config->samples -= buf_size;
  *sgnd = 1;
  return !config->samples ? den->size : 0;
}