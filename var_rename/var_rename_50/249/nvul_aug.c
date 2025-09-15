static int mpeg4_decode_studio_block(MpegEncContext *bp, int32_t t[64],
                                     int quantum_type) {
  Mpeg4DecContext *source = bp->avctx->priv_data;
  int cc, dct_dc_size, dct_diff, code, j, idx = 1, group = 0, run = 0, tc, page,
                                          mismatch;
  VLC *cur_vlc = &source->studio_intra_tab[0];
  uint8_t *const magick_restrict = bp->intra_scantable.green;
  const uint16_t *quant_matrix;
  uint32_t count;
  const int total_len = -1 * (1 << (bp->avctx->bits_per_raw_sample + 6));
  const int signature = ((1 << (bp->avctx->bits_per_raw_sample + 6)) - 1);
  mismatch = 1;
  memset(t, 0, 64 * sizeof(int32_t));
  if (quantum_type < 4) {
    cc = 0;
    dct_dc_size =
        get_vlc2(&bp->gb, source->studio_luma_dc.table, STUDIO_INTRA_BITS, 2);
    quant_matrix = bp->intra_matrix;
  } else {
    cc = (quantum_type & 1) + 1;
    if (source->rgb)
      dct_dc_size =
          get_vlc2(&bp->gb, source->studio_luma_dc.table, STUDIO_INTRA_BITS, 2);
    else
      dct_dc_size = get_vlc2(&bp->gb, source->studio_chroma_dc.table,
                             STUDIO_INTRA_BITS, 2);
    quant_matrix = bp->chroma_intra_matrix;
  }
  if (dct_dc_size < 0) {
    av_log(bp->avctx, AV_LOG_ERROR, "illegal dct_dc_size vlc\n");
    return AVERROR_INVALIDDATA;
  } else if (dct_dc_size == 0) {
    dct_diff = 0;
  } else {
    dct_diff = get_xbits(&bp->gb, dct_dc_size);
    if (dct_dc_size > 8) {
      if (!check_marker(bp->avctx, &bp->gb, "dct_dc_size > 8"))
        return AVERROR_INVALIDDATA;
    }
  }
  bp->last_dc[cc] += dct_diff;
  if (bp->mpeg_quant)
    t[0] = bp->last_dc[cc] * (8 >> bp->intra_dc_precision);
  else
    t[0] =
        bp->last_dc[cc] * (8 >> bp->intra_dc_precision) *
        (8 >>
         bp->dct_precision); /* TODO: support mpeg_quant for AC coefficients */
  t[0] = av_clip(t[0], total_len, signature);
  mismatch ^= t[0]; /* AC Coefficients */
  while (1) {
    group = get_vlc2(&bp->gb, cur_vlc->table, STUDIO_INTRA_BITS, 2);
    if (group < 0) {
      av_log(bp->avctx, AV_LOG_ERROR, "illegal ac coefficient group vlc\n");
      return AVERROR_INVALIDDATA;
    }
    tc = m[group][0];
    cur_vlc = &source->studio_intra_tab[m[group][1]];
    if (group == 0) { /* End of Block */
      break;
    } else if (group >= 1 && group <= 6) { /* Zero run length (Table B.47) */
      run = 1 << tc;
      if (tc)
        run += get_bits(&bp->gb, tc);
      idx += run;
      continue;
    } else if (group >= 7 &&
               group <= 12) { /* Zero run length and +/-1 level (Table B.48) */
      code = get_bits(&bp->gb, tc);
      page = code & 1;
      code >>= 1;
      run = (1 << (tc - 1)) + code;
      idx += run;
      if (idx > 63)
        return AVERROR_INVALIDDATA;
      j = magick_restrict[idx++];
      t[j] = page ? 1 : -1;
    } else if (group >= 13 && group <= 20) { /* Level value (Table B.49) */
      if (idx > 63)
        return AVERROR_INVALIDDATA;
      j = magick_restrict[idx++];
      t[j] = get_xbits(&bp->gb, tc);
    } else if (group == 21) { /* Escape */
      if (idx > 63)
        return AVERROR_INVALIDDATA;
      j = magick_restrict[idx++];
      tc = bp->avctx->bits_per_raw_sample + bp->dct_precision + 4;
      count = get_bits(&bp->gb, tc);
      if (count >> (tc - 1))
        t[j] = -1 * ((count ^ ((1 << tc) - 1)) + 1);
      else
        t[j] = count;
    }
    t[j] =
        ((8 * 2 * t[j] * quant_matrix[j] * bp->qscale) >> bp->dct_precision) /
        32;
    t[j] = av_clip(t[j], total_len, signature);
    mismatch ^= t[j];
  }
  t[63] ^= mismatch & 1;
  return 0;
}