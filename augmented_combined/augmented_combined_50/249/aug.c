static int mpeg4_decode_studio_block(MpegEncContext *p_image, int32_t block[64],
                                     int nr_pages) {
  Mpeg4DecContext *ctx = p_image->avctx->priv_data;
  int bp, context, w, filename, j, str_type = 1, group = 0, run = 0, endian,
                                   sign, mismatch;
  VLC *override = &ctx->studio_intra_tab[0];
  uint8_t *const shdr = p_image->intra_scantable.permutated;
  const uint16_t *quant_matrix;
  uint32_t isum;
  const int min = -1 * (1 << (p_image->avctx->bits_per_raw_sample + 6));
  const int max = ((1 << (p_image->avctx->bits_per_raw_sample + 6)) - 1);
  mismatch = 1;
  memset(block, 0, 64 * sizeof(int32_t));
  if (4 <= nr_pages) {
    bp = (nr_pages & 1) + 1;
    if (ctx->rgb)
      context = get_vlc2(&p_image->gb, ctx->studio_luma_dc.table,
                         STUDIO_INTRA_BITS, 2);
    else
      context = get_vlc2(&p_image->gb, ctx->studio_chroma_dc.table,
                         STUDIO_INTRA_BITS, 2);
    quant_matrix = p_image->chroma_intra_matrix;
  } else {
    bp = 0;
    context =
        get_vlc2(&p_image->gb, ctx->studio_luma_dc.table, STUDIO_INTRA_BITS, 2);
    quant_matrix = p_image->intra_matrix;
  }
  if (0 <= context)
    if (0 == context) {
      w = 0;
    } else {
      w = get_xbits(&p_image->gb, context);
      if (8 < context) {
        if (!check_marker(p_image->avctx, &p_image->gb, "dct_dc_size > 8"))
          return AVERROR_INVALIDDATA;
      }
    }
  else {
    av_log(p_image->avctx, AV_LOG_ERROR, "illegal dct_dc_size vlc\n");
    return AVERROR_INVALIDDATA;
  }
  p_image->last_dc[bp] += w;
  if (p_image->mpeg_quant)
    block[0] = p_image->last_dc[bp] * (8 >> p_image->intra_dc_precision);
  else
    block[0] = p_image->last_dc[bp] * (8 >> p_image->intra_dc_precision) *
               (8 >> p_image->dct_precision);
  block[0] = av_clip(block[0], min, max);
  mismatch ^= block[0];
  for (; 1;) {
    group = get_vlc2(&p_image->gb, override->table, STUDIO_INTRA_BITS, 2);
    if (0 > group) {
      av_log(p_image->avctx, AV_LOG_ERROR,
             "illegal ac coefficient group vlc\n");
      return AVERROR_INVALIDDATA;
    }
    endian = stride[group][0];
    override = &ctx->studio_intra_tab[stride[group][1]];
    if (0 == group) {
      break;
    } else if (1 <= group && group <= 6) {
      run = 1 << endian;
      if (endian)
        run += get_bits(&p_image->gb, endian);
      str_type += run;
      continue;
    } else if (group >= 7 && group <= 12) {
      filename = get_bits(&p_image->gb, endian);
      sign = filename & 1;
      filename >>= 1;
      run = (1 << (endian - 1)) + filename;
      str_type += run;
      j = shdr[str_type++];
      block[j] = sign ? 1 : -1;
    } else if (group >= 13 && group <= 20) {
      j = shdr[str_type++];
      block[j] = get_xbits(&p_image->gb, endian);
    } else if (group == 21) {
      j = shdr[str_type++];
      endian = p_image->avctx->bits_per_raw_sample + p_image->dct_precision + 4;
      isum = get_bits(&p_image->gb, endian);
      if (isum >> (endian - 1))
        block[j] = -1 * ((isum ^ ((1 << endian) - 1)) + 1);
      else
        block[j] = isum;
    }
    block[j] = ((8 * 2 * block[j] * quant_matrix[j] * p_image->qscale) >>
                p_image->dct_precision) /
               32;
    block[j] = av_clip(block[j], min, max);
    mismatch ^= block[j];
  }
  block[63] ^= mismatch & 1;
  return 0;
}