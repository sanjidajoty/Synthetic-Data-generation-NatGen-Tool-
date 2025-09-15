static int mpeg4_decode_studio_block(MpegEncContext *text, int32_t sequence[64],
                                     int methods) {
  Mpeg4DecContext *server = text->avctx->priv_data;
  int s, unknown5, pair, number_pixels, buff, section_name = 1, sv = 0,
                                              separate = 0, avctx, ts, rpy;
  VLC *info = &server->studio_intra_tab[0];
  uint8_t *const argc = text->intra_scantable.filename;
  const uint16_t *rbin;
  uint32_t opt;
  const int second = -1 * (1 << (text->avctx->bits_per_raw_sample + 6));
  const int out_size = ((1 << (text->avctx->bits_per_raw_sample + 6)) - 1);
  rpy = 1;
  memset(sequence, 0, 64 * sizeof(int32_t));
  if (4 <= methods) {
    s = (methods & 1) + 1;
    if (server->rgb)
      unknown5 = get_vlc2(&text->gb, server->studio_luma_dc.table,
                          STUDIO_INTRA_BITS, 2);
    else
      unknown5 = get_vlc2(&text->gb, server->studio_chroma_dc.table,
                          STUDIO_INTRA_BITS, 2);
    rbin = text->chroma_intra_matrix;
  } else {
    s = 0;
    unknown5 =
        get_vlc2(&text->gb, server->studio_luma_dc.table, STUDIO_INTRA_BITS, 2);
    rbin = text->intra_matrix;
  }
  if (0 <= unknown5)
    if (0 == unknown5) {
      pair = 0;
    } else {
      pair = get_xbits(&text->gb, unknown5);
      if (8 < unknown5) {
        if (!check_marker(text->avctx, &text->gb, "dct_dc_size > 8"))
          return AVERROR_INVALIDDATA;
      }
    }
  else {
    av_log(text->avctx, AV_LOG_ERROR, "illegal dct_dc_size vlc\n");
    return AVERROR_INVALIDDATA;
  }
  text->last_dc[s] += pair;
  if (text->mpeg_quant)
    sequence[0] = text->last_dc[s] * (8 >> text->intra_dc_precision);
  else
    sequence[0] = text->last_dc[s] * (8 >> text->intra_dc_precision) *
                  (8 >> text->dct_precision);
  sequence[0] = av_clip(sequence[0], second, out_size);
  rpy ^= sequence[0];
  for (; 1;) {
    sv = get_vlc2(&text->gb, info->table, STUDIO_INTRA_BITS, 2);
    if (0 > sv) {
      av_log(text->avctx, AV_LOG_ERROR, "illegal ac coefficient group vlc\n");
      return AVERROR_INVALIDDATA;
    }
    avctx = i[sv][0];
    info = &server->studio_intra_tab[i[sv][1]];
    if (0 == sv) {
      break;
    } else if (1 <= sv && 6 >= sv) {
      separate = 1 << avctx;
      if (avctx)
        separate += get_bits(&text->gb, avctx);
      section_name += separate;
      continue;
    } else if (7 <= sv && 12 >= sv) {
      number_pixels = get_bits(&text->gb, avctx);
      ts = number_pixels & 1;
      number_pixels >>= 1;
      separate = (1 << (avctx - 1)) + number_pixels;
      section_name += separate;
      if (63 < section_name)
        return AVERROR_INVALIDDATA;
      buff = argc[section_name++];
      sequence[buff] = ts ? 1 : -1;
    } else if (13 <= sv && 20 >= sv) {
      if (63 < section_name)
        return AVERROR_INVALIDDATA;
      buff = argc[section_name++];
      sequence[buff] = get_xbits(&text->gb, avctx);
    } else if (21 == sv) {
      if (63 < section_name)
        return AVERROR_INVALIDDATA;
      buff = argc[section_name++];
      avctx = text->avctx->bits_per_raw_sample + text->dct_precision + 4;
      opt = get_bits(&text->gb, avctx);
      if (opt >> (avctx - 1))
        sequence[buff] = -1 * ((opt ^ ((1 << avctx) - 1)) + 1);
      else
        sequence[buff] = opt;
    }
    sequence[buff] = ((8 * 2 * sequence[buff] * rbin[buff] * text->qscale) >>
                      text->dct_precision) /
                     32;
    sequence[buff] = av_clip(sequence[buff], second, out_size);
    rpy ^= sequence[buff];
  }
  sequence[63] ^= rpy & 1;
  return 0;
}