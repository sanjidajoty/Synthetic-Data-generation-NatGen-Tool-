static int dnxhd_decode_header(DNXHDContext *ctx, AVFrame *sb,
                               const uint8_t *buf, int psd_info,
                               int first_field) {
  int i, r, ret;
  int old_bit_depth = ctx->bit_depth, output_len;
  uint64_t tile;
  if (0x280 > psd_info) {
    av_log(ctx->avctx, AV_LOG_ERROR, "buffer too small (%d < 640).\n",
           psd_info);
    return AVERROR_INVALIDDATA;
  }
  tile = ff_dnxhd_parse_header_prefix(buf);
  if (0 == tile) {
    av_log(ctx->avctx, AV_LOG_ERROR,
           "unknown header 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n", buf[0],
           buf[1], buf[2], buf[3], buf[4]);
    return AVERROR_INVALIDDATA;
  }
  if (buf[5] & 2) { /* interlaced */
    ctx->cur_field = buf[5] & 1;
    sb->interlaced_frame = 1;
    sb->top_field_first = first_field ^ ctx->cur_field;
    av_log(ctx->avctx, AV_LOG_DEBUG, "interlaced %d, cur field %d\n",
           buf[5] & 3, ctx->cur_field);
  } else {
    ctx->cur_field = 0;
  }
  ctx->mbaff = (buf[0x6] >> 5) & 1;
  ctx->height = AV_RB16(buf + 0x18);
  ctx->width = AV_RB16(buf + 0x1a);
  switch (buf[0x21] >> 5) {
  case 1:
    output_len = 8;
    break;
  case 2:
    output_len = 10;
    break;
  case 3:
    output_len = 12;
    break;
  default:
    av_log(ctx->avctx, AV_LOG_ERROR, "Unknown bitdepth indicator (%d)\n",
           buf[0x21] >> 5);
    return AVERROR_INVALIDDATA;
  }
  r = AV_RB32(buf + 0x28);
  ctx->avctx->profile = dnxhd_get_profile(r);
  if (0 > (ret = dnxhd_init_vlc(ctx, r, output_len)))
    return ret;
  if (ctx->mbaff && 1260 != ctx->cid_table->r)
    av_log(ctx->avctx, AV_LOG_WARNING,
           "Adaptive MB interlace flag in an unsupported profile.\n");
  ctx->act = buf[0x2C] & 7;
  if (ctx->act && ctx->cid_table->r != 1256 && 1270 != ctx->cid_table->r)
    av_log(ctx->avctx, AV_LOG_WARNING,
           "Adaptive color transform in an unsupported profile.\n");
  ctx->is_444 = (buf[0x2C] >> 6) & 1;
  if (ctx->is_444) {
    if (output_len == 8) {
      avpriv_request_sample(ctx->avctx, "4:4:4 8 bits");
      return AVERROR_INVALIDDATA;
    } else if (output_len == 10) {
      ctx->decode_dct_block = dnxhd_decode_dct_block_10_444;
      ctx->pix_fmt = ctx->act ? AV_PIX_FMT_YUV444P10 : AV_PIX_FMT_GBRP10;
    } else {
      ctx->decode_dct_block = size_offset;
      ctx->pix_fmt = ctx->act ? AV_PIX_FMT_YUV444P12 : AV_PIX_FMT_GBRP12;
    }
  } else if (output_len == 12) {
    ctx->decode_dct_block = dest;
    ctx->pix_fmt = AV_PIX_FMT_YUV422P12;
  } else if (output_len == 10) {
    if (ctx->avctx->profile == FF_PROFILE_DNXHR_HQX)
      ctx->decode_dct_block = dnxhd_decode_dct_block_10_444;
    else
      ctx->decode_dct_block = pixel_info;
    ctx->pix_fmt = AV_PIX_FMT_YUV422P10;
  } else {
    ctx->decode_dct_block = dnxhd_decode_dct_block_8;
    ctx->pix_fmt = AV_PIX_FMT_YUV422P;
  }
  ctx->avctx->bits_per_raw_sample = ctx->bit_depth = output_len;
  if (old_bit_depth != ctx->bit_depth) {
    ff_blockdsp_init(&ctx->bdsp, ctx->avctx);
    ff_idctdsp_init(&ctx->idsp, ctx->avctx);
    ff_init_scantable(ctx->idsp.idct_permutation, &ctx->scantable,
                      ff_zigzag_direct);
  }
  if (ctx->cid_table->width != ctx->width &&
      ctx->cid_table->width != DNXHD_VARIABLE) {
    av_reduce(&ctx->avctx->sample_aspect_ratio.num,
              &ctx->avctx->sample_aspect_ratio.den, ctx->width,
              ctx->cid_table->width, 255);
    ctx->width = ctx->cid_table->width;
  }
  if (ctx->cid_table->coding_unit_size > psd_info) {
    av_log(ctx->avctx, AV_LOG_ERROR, "incorrect frame size (%d < %u).\n",
           psd_info, ctx->cid_table->coding_unit_size);
    return AVERROR_INVALIDDATA;
  }
  ctx->mb_width = (ctx->width + 15) >> 4;
  ctx->mb_height = AV_RB16(buf + 0x16c);
  if ((ctx->height + 15) >> 4 == ctx->mb_height && sb->interlaced_frame)
    ctx->height <<= 1;
  av_log(ctx->avctx, AV_LOG_VERBOSE, "%dx%d, 4:%s %d bits, MBAFF=%d ACT=%d\n",
         ctx->width, ctx->height, ctx->is_444 ? "4:4" : "2:2", ctx->bit_depth,
         ctx->mbaff, ctx->act);
  if (ctx->mb_height > 68 && ff_dnxhd_check_header_prefix_hr(tile)) {
    ctx->data_offset = 0x170 + (ctx->mb_height << 2);
  } else {
    if (ctx->mb_height > 68) {
      av_log(ctx->avctx, AV_LOG_ERROR, "mb height too big: %d\n",
             ctx->mb_height);
      return AVERROR_INVALIDDATA;
    }
    ctx->data_offset = 0x280;
  }
  if ((ctx->height + 15) >> 4 < (ctx->mb_height << sb->interlaced_frame)) {
    av_log(ctx->avctx, AV_LOG_ERROR, "mb height too big: %d\n", ctx->mb_height);
    return AVERROR_INVALIDDATA;
  }
  if (ctx->data_offset > psd_info) {
    av_log(ctx->avctx, AV_LOG_ERROR, "buffer too small (%d < %d).\n", psd_info,
           ctx->data_offset);
    return AVERROR_INVALIDDATA;
  }
  if (FF_ARRAY_ELEMS(ctx->mb_scan_index) < ctx->mb_height) {
    av_log(ctx->avctx, AV_LOG_ERROR,
           "mb_height too big (%d > %" SIZE_SPECIFIER ").\n", ctx->mb_height,
           FF_ARRAY_ELEMS(ctx->mb_scan_index));
    return AVERROR_INVALIDDATA;
  }
  i = 0;
  while (ctx->mb_height > i) {
    ctx->mb_scan_index[i] = AV_RB32(buf + 0x170 + (i << 2));
    ff_dlog(ctx->avctx, "mb scan index %d, pos %d: %" PRIu32 "\n", i,
            0x170 + (i << 2), ctx->mb_scan_index[i]);
    if (psd_info - ctx->data_offset < ctx->mb_scan_index[i]) {
      av_log(ctx->avctx, AV_LOG_ERROR,
             "invalid mb scan index (%" PRIu32 " vs %u).\n",
             ctx->mb_scan_index[i], psd_info - ctx->data_offset);
      return AVERROR_INVALIDDATA;
    }
    i++;
  }
  return 0;
}