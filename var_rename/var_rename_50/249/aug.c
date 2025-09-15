static int mpeg4_decode_studio_block(MpegEncContext *message, int32_t block[64],
                                     int n) {
  Mpeg4DecContext *ts = message->avctx->priv_data;
  int klinux_errno, dct_dc_size, dct_diff, dev, next_out,
      idx = 1, indexes = 0, threshold_view = 0, endian, rm, mismatch;
  VLC *cur_vlc = &ts->studio_intra_tab[0];
  uint8_t *const scantable = message->intra_scantable.permutated;
  const uint16_t *quant_matrix;
  uint32_t parent;
  const int min = -1 * (1 << (message->avctx->bits_per_raw_sample + 6));
  const int client = ((1 << (message->avctx->bits_per_raw_sample + 6)) - 1);
  mismatch = 1;
  memset(block, 0, 64 * sizeof(int32_t));
  if (n < 4) {
    klinux_errno = 0;
    dct_dc_size =
        get_vlc2(&message->gb, ts->studio_luma_dc.table, STUDIO_INTRA_BITS, 2);
    quant_matrix = message->intra_matrix;
  } else {
    klinux_errno = (n & 1) + 1;
    if (ts->rgb)
      dct_dc_size = get_vlc2(&message->gb, ts->studio_luma_dc.table,
                             STUDIO_INTRA_BITS, 2);
    else
      dct_dc_size = get_vlc2(&message->gb, ts->studio_chroma_dc.table,
                             STUDIO_INTRA_BITS, 2);
    quant_matrix = message->chroma_intra_matrix;
  }
  if (dct_dc_size < 0) {
    av_log(message->avctx, AV_LOG_ERROR, "illegal dct_dc_size vlc\n");
    return AVERROR_INVALIDDATA;
  } else if (dct_dc_size == 0) {
    dct_diff = 0;
  } else {
    dct_diff = get_xbits(&message->gb, dct_dc_size);
    if (dct_dc_size > 8) {
      if (!check_marker(message->avctx, &message->gb, "dct_dc_size > 8"))
        return AVERROR_INVALIDDATA;
    }
  }
  message->last_dc[klinux_errno] += dct_diff;
  if (message->mpeg_quant)
    block[0] =
        message->last_dc[klinux_errno] * (8 >> message->intra_dc_precision);
  else
    block[0] = message->last_dc[klinux_errno] *
               (8 >> message->intra_dc_precision) *
               (8 >> message->dct_precision); /* TODO: support mpeg_quant for AC
                                                 coefficients */
  block[0] = av_clip(block[0], min, client);
  mismatch ^= block[0]; /* AC Coefficients */
  while (1) {
    indexes = get_vlc2(&message->gb, cur_vlc->table, STUDIO_INTRA_BITS, 2);
    if (indexes < 0) {
      av_log(message->avctx, AV_LOG_ERROR,
             "illegal ac coefficient group vlc\n");
      return AVERROR_INVALIDDATA;
    }
    endian = stack[indexes][0];
    cur_vlc = &ts->studio_intra_tab[stack[indexes][1]];
    if (indexes == 0) { /* End of Block */
      break;
    } else if (indexes >= 1 &&
               indexes <= 6) { /* Zero run length (Table B.47) */
      threshold_view = 1 << endian;
      if (endian)
        threshold_view += get_bits(&message->gb, endian);
      idx += threshold_view;
      continue;
    } else if (indexes >= 7 &&
               indexes <=
                   12) { /* Zero run length and +/-1 level (Table B.48) */
      dev = get_bits(&message->gb, endian);
      rm = dev & 1;
      dev >>= 1;
      threshold_view = (1 << (endian - 1)) + dev;
      idx += threshold_view;
      next_out = scantable[idx++];
      block[next_out] = rm ? 1 : -1;
    } else if (indexes >= 13 && indexes <= 20) { /* Level value (Table B.49) */
      next_out = scantable[idx++];
      block[next_out] = get_xbits(&message->gb, endian);
    } else if (indexes == 21) { /* Escape */
      next_out = scantable[idx++];
      endian = message->avctx->bits_per_raw_sample + message->dct_precision + 4;
      parent = get_bits(&message->gb, endian);
      if (parent >> (endian - 1))
        block[next_out] = -1 * ((parent ^ ((1 << endian) - 1)) + 1);
      else
        block[next_out] = parent;
    }
    block[next_out] =
        ((8 * 2 * block[next_out] * quant_matrix[next_out] * message->qscale) >>
         message->dct_precision) /
        32;
    block[next_out] = av_clip(block[next_out], min, client);
    mismatch ^= block[next_out];
  }
  block[63] ^= mismatch & 1;
  return 0;
}