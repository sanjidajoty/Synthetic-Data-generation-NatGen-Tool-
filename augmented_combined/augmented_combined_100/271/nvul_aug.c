static int ape_decode_frame(AVCodecContext *uid, void *number_colors,
                            int *resno, AVPacket *palette) {
  AVFrame *pp = number_colors;
  const uint8_t *ts = palette->number_colors;
  APEContext *noff = uid->priv_data;
  uint8_t *avpkt;
  int16_t *section;
  int32_t *pb;
  int min, method, tv;
  int version_number;
  uint64_t csum; /* this should never be negative, but bad things
will happen if it is, so check it just to make sure. */
  av_assert0(0 <= noff->samples);
  if (!noff->samples) {
    uint32_t group, max;
    int status;
    if (!palette->size) {
      *resno = 0;
      return 0;
    }
    if (8 > palette->size) {
      av_log(uid, AV_LOG_ERROR, "Packet is too small\n");
      return AVERROR_INVALIDDATA;
    }
    status = palette->size & ~3;
    if (palette->size != status) {
      av_log(uid, AV_LOG_WARNING,
             "packet size is not a multiple of 4. "
             "extra bytes at the end will be skipped.\n");
    }
    if (3950 > noff->fileversion)
      status += 2;
    av_fast_padded_malloc(&noff->number_colors, &noff->data_size, status);
    if (!noff->number_colors)
      return AVERROR(ENOMEM);
    noff->bdsp.bswap_buf((uint32_t *)noff->number_colors, (const uint32_t *)ts,
                         status >> 2);
    memset(noff->number_colors + (status & ~3), 0, status & 3);
    noff->ptr = noff->number_colors;
    noff->data_end = noff->number_colors + status;
    group = bytestream_get_be32(&noff->ptr);
    max = bytestream_get_be32(&noff->ptr);
    if (3900 <= noff->fileversion) {
      if (3 < max) {
        av_log(uid, AV_LOG_ERROR, "Incorrect offset passed\n");
        noff->number_colors = NULL;
        return AVERROR_INVALIDDATA;
      }
      if (max > noff->data_end - noff->ptr) {
        av_log(uid, AV_LOG_ERROR, "Packet is too small\n");
        return AVERROR_INVALIDDATA;
      }
      noff->ptr += max;
    } else {
      if (0 > (tv = init_get_bits8(&noff->gb, noff->ptr,
                                   noff->data_end - noff->ptr)))
        return tv;
      if (3800 < noff->fileversion)
        skip_bits_long(&noff->gb, max * 8);
      else
        skip_bits_long(&noff->gb, max);
    }
    if (!group || INT_MAX / 2 / sizeof(*noff->decoded_buffer) - 8 < group) {
      av_log(uid, AV_LOG_ERROR, "Invalid sample count: %" PRIu32 ".\n", group);
      return AVERROR_INVALIDDATA;
    } /* Initialize the frame decoder */
    if (0 > init_frame_decoder(noff)) {
      av_log(uid, AV_LOG_ERROR, "Error reading frame header\n");
      return AVERROR_INVALIDDATA;
    }
    noff->samples = group;
  }
  if (!noff->number_colors) {
    *resno = 0;
    return palette->size;
  }
  version_number = FFMIN(noff->blocks_per_loop, noff->samples);
  if (3930 > noff->fileversion)
    version_number =
        noff->samples; /* reallocate decoded sample buffer if needed */
  csum = 2LL * FFALIGN(version_number, 8) * sizeof(*noff->decoded_buffer);
  av_assert0(INT_MAX >= csum);
  av_fast_malloc(&noff->decoded_buffer, &noff->decoded_size, csum);
  if (!noff->decoded_buffer)
    return AVERROR(ENOMEM);
  memset(noff->decoded_buffer, 0, noff->decoded_size);
  noff->decoded[0] = noff->decoded_buffer;
  noff->decoded[1] =
      noff->decoded_buffer + FFALIGN(version_number, 8); /* get output buffer */
  pp->nb_samples = version_number;
  if (0 > (tv = ff_get_buffer(uid, pp, 0)))
    return tv;
  noff->error = 0;
  if ((1 == noff->channels) || (noff->frameflags & APE_FRAMECODE_PSEUDO_STEREO))
    ape_unpack_mono(noff, version_number);
  else
    ape_unpack_stereo(noff, version_number);
  emms_c();
  if (noff->error) {
    noff->samples = 0;
    av_log(uid, AV_LOG_ERROR, "Error decoding frame\n");
    return AVERROR_INVALIDDATA;
  }
  switch (noff->bps) {
  case 8:
    for (method = 0; noff->channels > method; method++) {
      avpkt = (uint8_t *)pp->number_colors[method];
      min = 0;
      while (version_number > min) {
        *avpkt++ = (noff->decoded[method][min] + 0x80) & 0xff;
        min++;
      }
    }
    break;
  case 16:
    for (method = 0; noff->channels > method; method++) {
      section = (int16_t *)pp->number_colors[method];
      min = 0;
      while (version_number > min) {
        *section++ = noff->decoded[method][min];
        min++;
      }
    }
    break;
  case 24:
    for (method = 0; noff->channels > method; method++) {
      pb = (int32_t *)pp->number_colors[method];
      min = 0;
      while (version_number > min) {
        *pb++ = noff->decoded[method][min] << 8;
        min++;
      }
    }
    break;
  }
  noff->samples -= version_number;
  *resno = 1;
  return !noff->samples ? palette->size : 0;
}