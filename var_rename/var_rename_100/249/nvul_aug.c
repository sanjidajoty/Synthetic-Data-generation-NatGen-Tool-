static int mpeg4_decode_studio_block(MpegEncContext *profile,
                                     int32_t packets[64], int threshold_view) {
  Mpeg4DecContext *s_len = profile->avctx->priv_data;
  int first, obj, verdef, temp, ch, l = 1, rqst = 0, rs = 0, prec, metadata,
                                    sample_size;
  VLC *priv = &s_len->studio_intra_tab[0];
  uint8_t *const j = profile->intra_scantable.exception;
  const uint16_t *buff;
  uint32_t need;
  const int source = -1 * (1 << (profile->avctx->bits_per_raw_sample + 6));
  const int x1 = ((1 << (profile->avctx->bits_per_raw_sample + 6)) - 1);
  sample_size = 1;
  memset(packets, 0, 64 * sizeof(int32_t));
  if (threshold_view < 4) {
    first = 0;
    obj = get_vlc2(&profile->gb, s_len->studio_luma_dc.table, STUDIO_INTRA_BITS,
                   2);
    buff = profile->intra_matrix;
  } else {
    first = (threshold_view & 1) + 1;
    if (s_len->rgb)
      obj = get_vlc2(&profile->gb, s_len->studio_luma_dc.table,
                     STUDIO_INTRA_BITS, 2);
    else
      obj = get_vlc2(&profile->gb, s_len->studio_chroma_dc.table,
                     STUDIO_INTRA_BITS, 2);
    buff = profile->chroma_intra_matrix;
  }
  if (obj < 0) {
    av_log(profile->avctx, AV_LOG_ERROR, "illegal dct_dc_size vlc\n");
    return AVERROR_INVALIDDATA;
  } else if (obj == 0) {
    verdef = 0;
  } else {
    verdef = get_xbits(&profile->gb, obj);
    if (obj > 8) {
      if (!check_marker(profile->avctx, &profile->gb, "dct_dc_size > 8"))
        return AVERROR_INVALIDDATA;
    }
  }
  profile->last_dc[first] += verdef;
  if (profile->mpeg_quant)
    packets[0] = profile->last_dc[first] * (8 >> profile->intra_dc_precision);
  else
    packets[0] = profile->last_dc[first] * (8 >> profile->intra_dc_precision) *
                 (8 >> profile->dct_precision); /* TODO: support mpeg_quant for
                                                   AC coefficients */
  packets[0] = av_clip(packets[0], source, x1);
  sample_size ^= packets[0]; /* AC Coefficients */
  while (1) {
    rqst = get_vlc2(&profile->gb, priv->table, STUDIO_INTRA_BITS, 2);
    if (rqst < 0) {
      av_log(profile->avctx, AV_LOG_ERROR,
             "illegal ac coefficient group vlc\n");
      return AVERROR_INVALIDDATA;
    }
    prec = input[rqst][0];
    priv = &s_len->studio_intra_tab[input[rqst][1]];
    if (rqst == 0) { /* End of Block */
      break;
    } else if (rqst >= 1 && rqst <= 6) { /* Zero run length (Table B.47) */
      rs = 1 << prec;
      if (prec)
        rs += get_bits(&profile->gb, prec);
      l += rs;
      continue;
    } else if (rqst >= 7 &&
               rqst <= 12) { /* Zero run length and +/-1 level (Table B.48) */
      temp = get_bits(&profile->gb, prec);
      metadata = temp & 1;
      temp >>= 1;
      rs = (1 << (prec - 1)) + temp;
      l += rs;
      if (l > 63)
        return AVERROR_INVALIDDATA;
      ch = j[l++];
      packets[ch] = metadata ? 1 : -1;
    } else if (rqst >= 13 && rqst <= 20) { /* Level value (Table B.49) */
      if (l > 63)
        return AVERROR_INVALIDDATA;
      ch = j[l++];
      packets[ch] = get_xbits(&profile->gb, prec);
    } else if (rqst == 21) { /* Escape */
      if (l > 63)
        return AVERROR_INVALIDDATA;
      ch = j[l++];
      prec = profile->avctx->bits_per_raw_sample + profile->dct_precision + 4;
      need = get_bits(&profile->gb, prec);
      if (need >> (prec - 1))
        packets[ch] = -1 * ((need ^ ((1 << prec) - 1)) + 1);
      else
        packets[ch] = need;
    }
    packets[ch] = ((8 * 2 * packets[ch] * buff[ch] * profile->qscale) >>
                   profile->dct_precision) /
                  32;
    packets[ch] = av_clip(packets[ch], source, x1);
    sample_size ^= packets[ch];
  }
  packets[63] ^= sample_size & 1;
  return 0;
}