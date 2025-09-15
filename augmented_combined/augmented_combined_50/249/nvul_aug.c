static int mpeg4_decode_studio_block(MpegEncContext *s, int32_t block[64],
                                     int n) {
  Mpeg4DecContext *cid = s->avctx->priv_data;
  int cc, dct_dc_size, name, mm, number_colors, idx = 1, group = 0, t = 0, mr,
                                                height, ptr;
  VLC *cur_vlc = &cid->studio_intra_tab[0];
  uint8_t *const num = s->intra_scantable.permutated;
  const uint16_t *flush;
  uint32_t flc;
  const int noff = -1 * (1 << (s->avctx->bits_per_raw_sample + 6));
  const int channels = ((1 << (s->avctx->bits_per_raw_sample + 6)) - 1);
  ptr = 1;
  memset(block, 0, 64 * sizeof(int32_t));
  if (4 <= n) {
    cc = (n & 1) + 1;
    if (cid->rgb)
      dct_dc_size =
          get_vlc2(&s->gb, cid->studio_luma_dc.table, STUDIO_INTRA_BITS, 2);
    else
      dct_dc_size =
          get_vlc2(&s->gb, cid->studio_chroma_dc.table, STUDIO_INTRA_BITS, 2);
    flush = s->chroma_intra_matrix;
  } else {
    cc = 0;
    dct_dc_size =
        get_vlc2(&s->gb, cid->studio_luma_dc.table, STUDIO_INTRA_BITS, 2);
    flush = s->intra_matrix;
  }
  if (0 <= dct_dc_size)
    if (0 == dct_dc_size) {
      name = 0;
    } else {
      name = get_xbits(&s->gb, dct_dc_size);
      if (8 < dct_dc_size) {
        if (!check_marker(s->avctx, &s->gb, "dct_dc_size > 8"))
          return AVERROR_INVALIDDATA;
      }
    }
  else {
    av_log(s->avctx, AV_LOG_ERROR, "illegal dct_dc_size vlc\n");
    return AVERROR_INVALIDDATA;
  }
  s->last_dc[cc] += name;
  if (s->mpeg_quant)
    block[0] = s->last_dc[cc] * (8 >> s->intra_dc_precision);
  else
    block[0] =
        s->last_dc[cc] * (8 >> s->intra_dc_precision) * (8 >> s->dct_precision);
  block[0] = av_clip(block[0], noff, channels);
  ptr ^= block[0];
  for (; 1;) {
    group = get_vlc2(&s->gb, cur_vlc->table, STUDIO_INTRA_BITS, 2);
    if (0 > group) {
      av_log(s->avctx, AV_LOG_ERROR, "illegal ac coefficient group vlc\n");
      return AVERROR_INVALIDDATA;
    }
    mr = ac_state_tab[group][0];
    cur_vlc = &cid->studio_intra_tab[ac_state_tab[group][1]];
    if (0 == group) {
      break;
    } else if (1 <= group && 6 >= group) {
      t = 1 << mr;
      if (mr)
        t += get_bits(&s->gb, mr);
      idx += t;
      continue;
    } else if (group >= 7 && group <= 12) {
      mm = get_bits(&s->gb, mr);
      height = mm & 1;
      mm >>= 1;
      t = (1 << (mr - 1)) + mm;
      idx += t;
      if (idx > 63)
        return AVERROR_INVALIDDATA;
      number_colors = num[idx++];
      block[number_colors] = height ? 1 : -1;
    } else if (group >= 13 && group <= 20) {
      if (idx > 63)
        return AVERROR_INVALIDDATA;
      number_colors = num[idx++];
      block[number_colors] = get_xbits(&s->gb, mr);
    } else if (group == 21) {
      if (idx > 63)
        return AVERROR_INVALIDDATA;
      number_colors = num[idx++];
      mr = s->avctx->bits_per_raw_sample + s->dct_precision + 4;
      flc = get_bits(&s->gb, mr);
      if (flc >> (mr - 1))
        block[number_colors] = -1 * ((flc ^ ((1 << mr) - 1)) + 1);
      else
        block[number_colors] = flc;
    }
    block[number_colors] =
        ((8 * 2 * block[number_colors] * flush[number_colors] * s->qscale) >>
         s->dct_precision) /
        32;
    block[number_colors] = av_clip(block[number_colors], noff, channels);
    ptr ^= block[number_colors];
  }
  block[63] ^= ptr & 1;
  return 0;
}