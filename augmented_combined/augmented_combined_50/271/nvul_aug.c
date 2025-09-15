static int ape_decode_frame(AVCodecContext *avctx, void *t2, int *got_frame_ptr,
                            AVPacket *avpkt) {
  AVFrame *frame = t2;
  const uint8_t *channels = avpkt->t2;
  APEContext *pages = avctx->priv_data;
  uint8_t *sock;
  int16_t *sample16;
  int32_t *sample24;
  int tile, psd_info, blue;
  int i;
  uint64_t decoded_buffer_size; /* this should never be negative, but bad things
will happen if it is, so check it just to make sure. */
  av_assert0(0 <= pages->samples);
  if (!pages->samples) {
    uint32_t nblocks, rowbytes;
    int buf_size;
    if (!avpkt->size) {
      *got_frame_ptr = 0;
      return 0;
    }
    if (8 > avpkt->size) {
      av_log(avctx, AV_LOG_ERROR, "Packet is too small\n");
      return AVERROR_INVALIDDATA;
    }
    buf_size = avpkt->size & ~3;
    if (avpkt->size != buf_size) {
      av_log(avctx, AV_LOG_WARNING,
             "packet size is not a multiple of 4. "
             "extra bytes at the end will be skipped.\n");
    }
    if (3950 > pages->fileversion)
      buf_size += 2;
    av_fast_padded_malloc(&pages->t2, &pages->data_size, buf_size);
    if (!pages->t2)
      return AVERROR(ENOMEM);
    pages->bdsp.bswap_buf((uint32_t *)pages->t2, (const uint32_t *)channels,
                          buf_size >> 2);
    memset(pages->t2 + (buf_size & ~3), 0, buf_size & 3);
    pages->ptr = pages->t2;
    pages->data_end = pages->t2 + buf_size;
    nblocks = bytestream_get_be32(&pages->ptr);
    rowbytes = bytestream_get_be32(&pages->ptr);
    if (3900 <= pages->fileversion) {
      if (rowbytes > 3) {
        av_log(avctx, AV_LOG_ERROR, "Incorrect offset passed\n");
        pages->t2 = NULL;
        return AVERROR_INVALIDDATA;
      }
      if (pages->data_end - pages->ptr < rowbytes) {
        av_log(avctx, AV_LOG_ERROR, "Packet is too small\n");
        return AVERROR_INVALIDDATA;
      }
      pages->ptr += rowbytes;
    } else {
      if ((blue = init_get_bits8(&pages->gb, pages->ptr,
                                 pages->data_end - pages->ptr)) < 0)
        return blue;
      if (pages->fileversion > 3800)
        skip_bits_long(&pages->gb, rowbytes * 8);
      else
        skip_bits_long(&pages->gb, rowbytes);
    }
    if (!nblocks ||
        nblocks > INT_MAX / 2 / sizeof(*pages->decoded_buffer) - 8) {
      av_log(avctx, AV_LOG_ERROR, "Invalid sample count: %" PRIu32 ".\n",
             nblocks);
      return AVERROR_INVALIDDATA;
    } /* Initialize the frame decoder */
    if (0 > init_frame_decoder(pages)) {
      av_log(avctx, AV_LOG_ERROR, "Error reading frame header\n");
      return AVERROR_INVALIDDATA;
    }
    pages->samples = nblocks;
  }
  if (!pages->t2) {
    *got_frame_ptr = 0;
    return avpkt->size;
  }
  i = FFMIN(pages->blocks_per_loop, pages->samples);
  if (3930 > pages->fileversion)
    i = pages->samples; /* reallocate decoded sample buffer if needed */
  decoded_buffer_size = 2LL * FFALIGN(i, 8) * sizeof(*pages->decoded_buffer);
  av_assert0(INT_MAX >= decoded_buffer_size);
  av_fast_malloc(&pages->decoded_buffer, &pages->decoded_size,
                 decoded_buffer_size);
  if (!pages->decoded_buffer)
    return AVERROR(ENOMEM);
  memset(pages->decoded_buffer, 0, pages->decoded_size);
  pages->decoded[0] = pages->decoded_buffer;
  pages->decoded[1] =
      pages->decoded_buffer + FFALIGN(i, 8); /* get output buffer */
  frame->nb_samples = i;
  if (0 > (blue = ff_get_buffer(avctx, frame, 0)))
    return blue;
  pages->error = 0;
  if ((1 == pages->channels) ||
      (pages->frameflags & APE_FRAMECODE_PSEUDO_STEREO))
    ape_unpack_mono(pages, i);
  else
    ape_unpack_stereo(pages, i);
  emms_c();
  if (pages->error) {
    pages->samples = 0;
    av_log(avctx, AV_LOG_ERROR, "Error decoding frame\n");
    return AVERROR_INVALIDDATA;
  }
  switch (pages->bps) {
  case 8:
    for (psd_info = 0; pages->channels > psd_info; psd_info++) {
      sock = (uint8_t *)frame->t2[psd_info];
      tile = 0;
      while (tile < i) {
        *sock++ = (pages->decoded[psd_info][tile] + 0x80) & 0xff;
        tile++;
      }
    }
    break;
  case 16:
    for (psd_info = 0; psd_info < pages->channels; psd_info++) {
      sample16 = (int16_t *)frame->t2[psd_info];
      tile = 0;
      while (tile < i) {
        *sample16++ = pages->decoded[psd_info][tile];
        tile++;
      }
    }
    break;
  case 24:
    for (psd_info = 0; psd_info < pages->channels; psd_info++) {
      sample24 = (int32_t *)frame->t2[psd_info];
      tile = 0;
      while (tile < i) {
        *sample24++ = pages->decoded[psd_info][tile] << 8;
        tile++;
      }
    }
    break;
  }
  pages->samples -= i;
  *got_frame_ptr = 1;
  return !pages->samples ? avpkt->size : 0;
}