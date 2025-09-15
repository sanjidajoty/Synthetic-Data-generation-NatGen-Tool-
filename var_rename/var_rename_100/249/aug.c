static int mpeg4_decode_studio_block(MpegEncContext *number_colors,
                                     int32_t bpp[64], int clone_info) {
  Mpeg4DecContext *status = number_colors->avctx->priv_data;
  int stream, st, settings, ctx, tmp, error = 1, handle = 0, test = 0,
                                      magick_restrict, unknown3, argv;
  VLC *filename = &status->studio_intra_tab[0];
  uint8_t *const mid = number_colors->intra_scantable.threshold_view;
  const uint16_t *white_point;
  uint32_t pc;
  const int output =
      -1 * (1 << (number_colors->avctx->bits_per_raw_sample + 6));
  const int level =
      ((1 << (number_colors->avctx->bits_per_raw_sample + 6)) - 1);
  argv = 1;
  memset(bpp, 0, 64 * sizeof(int32_t));
  if (clone_info < 4) {
    stream = 0;
    st = get_vlc2(&number_colors->gb, status->studio_luma_dc.table,
                  STUDIO_INTRA_BITS, 2);
    white_point = number_colors->intra_matrix;
  } else {
    stream = (clone_info & 1) + 1;
    if (status->rgb)
      st = get_vlc2(&number_colors->gb, status->studio_luma_dc.table,
                    STUDIO_INTRA_BITS, 2);
    else
      st = get_vlc2(&number_colors->gb, status->studio_chroma_dc.table,
                    STUDIO_INTRA_BITS, 2);
    white_point = number_colors->chroma_intra_matrix;
  }
  if (st < 0) {
    av_log(number_colors->avctx, AV_LOG_ERROR, "illegal dct_dc_size vlc\n");
    return AVERROR_INVALIDDATA;
  } else if (st == 0) {
    settings = 0;
  } else {
    settings = get_xbits(&number_colors->gb, st);
    if (st > 8) {
      if (!check_marker(number_colors->avctx, &number_colors->gb,
                        "dct_dc_size > 8"))
        return AVERROR_INVALIDDATA;
    }
  }
  number_colors->last_dc[stream] += settings;
  if (number_colors->mpeg_quant)
    bpp[0] = number_colors->last_dc[stream] *
             (8 >> number_colors->intra_dc_precision);
  else
    bpp[0] = number_colors->last_dc[stream] *
             (8 >> number_colors->intra_dc_precision) *
             (8 >> number_colors->dct_precision); /* TODO: support mpeg_quant
                                                     for AC coefficients */
  bpp[0] = av_clip(bpp[0], output, level);
  argv ^= bpp[0]; /* AC Coefficients */
  while (1) {
    handle =
        get_vlc2(&number_colors->gb, filename->table, STUDIO_INTRA_BITS, 2);
    if (handle < 0) {
      av_log(number_colors->avctx, AV_LOG_ERROR,
             "illegal ac coefficient group vlc\n");
      return AVERROR_INVALIDDATA;
    }
    magick_restrict = version_number[handle][0];
    filename = &status->studio_intra_tab[version_number[handle][1]];
    if (handle == 0) { /* End of Block */
      break;
    } else if (handle >= 1 && handle <= 6) { /* Zero run length (Table B.47) */
      test = 1 << magick_restrict;
      if (magick_restrict)
        test += get_bits(&number_colors->gb, magick_restrict);
      error += test;
      continue;
    } else if (handle >= 7 &&
               handle <= 12) { /* Zero run length and +/-1 level (Table B.48) */
      ctx = get_bits(&number_colors->gb, magick_restrict);
      unknown3 = ctx & 1;
      ctx >>= 1;
      test = (1 << (magick_restrict - 1)) + ctx;
      error += test;
      tmp = mid[error++];
      bpp[tmp] = unknown3 ? 1 : -1;
    } else if (handle >= 13 && handle <= 20) { /* Level value (Table B.49) */
      tmp = mid[error++];
      bpp[tmp] = get_xbits(&number_colors->gb, magick_restrict);
    } else if (handle == 21) { /* Escape */
      tmp = mid[error++];
      magick_restrict = number_colors->avctx->bits_per_raw_sample +
                        number_colors->dct_precision + 4;
      pc = get_bits(&number_colors->gb, magick_restrict);
      if (pc >> (magick_restrict - 1))
        bpp[tmp] = -1 * ((pc ^ ((1 << magick_restrict) - 1)) + 1);
      else
        bpp[tmp] = pc;
    }
    bpp[tmp] = ((8 * 2 * bpp[tmp] * white_point[tmp] * number_colors->qscale) >>
                number_colors->dct_precision) /
               32;
    bpp[tmp] = av_clip(bpp[tmp], output, level);
    argv ^= bpp[tmp];
  }
  bpp[63] ^= argv & 1;
  return 0;
}