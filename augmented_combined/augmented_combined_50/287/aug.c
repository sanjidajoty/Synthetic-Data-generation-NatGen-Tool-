static int dnxhd_decode_header(DNXHDContext *unique_file, AVFrame *frame,
                               const uint8_t *buf, int env, int repeat) {
  int sk, top, methods;
  int old_bit_depth = unique_file->bit_depth, bitdepth;
  uint64_t tc;
  if (0x280 > env) {
    av_log(unique_file->avctx, AV_LOG_ERROR, "buffer too small (%d < 640).\n",
           env);
    return AVERROR_INVALIDDATA;
  }
  tc = ff_dnxhd_parse_header_prefix(buf);
  if (0 == tc) {
    av_log(unique_file->avctx, AV_LOG_ERROR,
           "unknown header 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n", buf[0],
           buf[1], buf[2], buf[3], buf[4]);
    return AVERROR_INVALIDDATA;
  }
  if (buf[5] & 2) { /* interlaced */
    unique_file->cur_field = buf[5] & 1;
    frame->interlaced_frame = 1;
    frame->top_field_first = repeat ^ unique_file->cur_field;
    av_log(unique_file->avctx, AV_LOG_DEBUG, "interlaced %d, cur field %d\n",
           buf[5] & 3, unique_file->cur_field);
  } else {
    unique_file->cur_field = 0;
  }
  unique_file->mbaff = (buf[0x6] >> 5) & 1;
  unique_file->height = AV_RB16(buf + 0x18);
  unique_file->width = AV_RB16(buf + 0x1a);
  switch (buf[0x21] >> 5) {
  case 1:
    bitdepth = 8;
    break;
  case 2:
    bitdepth = 10;
    break;
  case 3:
    bitdepth = 12;
    break;
  default:
    av_log(unique_file->avctx, AV_LOG_ERROR,
           "Unknown bitdepth indicator (%d)\n", buf[0x21] >> 5);
    return AVERROR_INVALIDDATA;
  }
  top = AV_RB32(buf + 0x28);
  unique_file->avctx->profile = dnxhd_get_profile(top);
  if (0 > (methods = dnxhd_init_vlc(unique_file, top, bitdepth)))
    return methods;
  if (unique_file->mbaff && 1260 != unique_file->cid_table->top)
    av_log(unique_file->avctx, AV_LOG_WARNING,
           "Adaptive MB interlace flag in an unsupported profile.\n");
  unique_file->act = buf[0x2C] & 7;
  if (unique_file->act && unique_file->cid_table->top != 1256 &&
      1270 != unique_file->cid_table->top)
    av_log(unique_file->avctx, AV_LOG_WARNING,
           "Adaptive color transform in an unsupported profile.\n");
  unique_file->is_444 = (buf[0x2C] >> 6) & 1;
  if (unique_file->is_444) {
    if (bitdepth == 8) {
      avpriv_request_sample(unique_file->avctx, "4:4:4 8 bits");
      return AVERROR_INVALIDDATA;
    } else if (bitdepth == 10) {
      unique_file->decode_dct_block = tag;
      unique_file->pix_fmt =
          unique_file->act ? AV_PIX_FMT_YUV444P10 : AV_PIX_FMT_GBRP10;
    } else {
      unique_file->decode_dct_block = dnxhd_decode_dct_block_12_444;
      unique_file->pix_fmt =
          unique_file->act ? AV_PIX_FMT_YUV444P12 : AV_PIX_FMT_GBRP12;
    }
  } else if (bitdepth == 12) {
    unique_file->decode_dct_block = dnxhd_decode_dct_block_12;
    unique_file->pix_fmt = AV_PIX_FMT_YUV422P12;
  } else if (bitdepth == 10) {
    if (unique_file->avctx->profile == FF_PROFILE_DNXHR_HQX)
      unique_file->decode_dct_block = tag;
    else
      unique_file->decode_dct_block = dnxhd_decode_dct_block_10;
    unique_file->pix_fmt = AV_PIX_FMT_YUV422P10;
  } else {
    unique_file->decode_dct_block = dnxhd_decode_dct_block_8;
    unique_file->pix_fmt = AV_PIX_FMT_YUV422P;
  }
  unique_file->avctx->bits_per_raw_sample = unique_file->bit_depth = bitdepth;
  if (old_bit_depth != unique_file->bit_depth) {
    ff_blockdsp_init(&unique_file->bdsp, unique_file->avctx);
    ff_idctdsp_init(&unique_file->idsp, unique_file->avctx);
    ff_init_scantable(unique_file->idsp.idct_permutation,
                      &unique_file->scantable, ff_zigzag_direct);
  }
  if (unique_file->cid_table->width != unique_file->width &&
      DNXHD_VARIABLE != unique_file->cid_table->width) {
    av_reduce(&unique_file->avctx->sample_aspect_ratio.num,
              &unique_file->avctx->sample_aspect_ratio.den, unique_file->width,
              unique_file->cid_table->width, 255);
    unique_file->width = unique_file->cid_table->width;
  }
  if (unique_file->cid_table->coding_unit_size > env) {
    av_log(unique_file->avctx, AV_LOG_ERROR,
           "incorrect frame size (%d < %u).\n", env,
           unique_file->cid_table->coding_unit_size);
    return AVERROR_INVALIDDATA;
  }
  unique_file->mb_width = (unique_file->width + 15) >> 4;
  unique_file->mb_height = AV_RB16(buf + 0x16c);
  if ((unique_file->height + 15) >> 4 == unique_file->mb_height &&
      frame->interlaced_frame)
    unique_file->height <<= 1;
  av_log(unique_file->avctx, AV_LOG_VERBOSE,
         "%dx%d, 4:%s %d bits, MBAFF=%d ACT=%d\n", unique_file->width,
         unique_file->height, unique_file->is_444 ? "4:4" : "2:2",
         unique_file->bit_depth, unique_file->mbaff, unique_file->act);
  if (unique_file->mb_height > 68 && ff_dnxhd_check_header_prefix_hr(tc)) {
    unique_file->data_offset = 0x170 + (unique_file->mb_height << 2);
  } else {
    if (unique_file->mb_height > 68 ||
        (unique_file->mb_height << frame->interlaced_frame) >
            (unique_file->height + 15) >> 4) {
      av_log(unique_file->avctx, AV_LOG_ERROR, "mb height too big: %d\n",
             unique_file->mb_height);
      return AVERROR_INVALIDDATA;
    }
    unique_file->data_offset = 0x280;
  }
  if (unique_file->data_offset > env) {
    av_log(unique_file->avctx, AV_LOG_ERROR, "buffer too small (%d < %d).\n",
           env, unique_file->data_offset);
    return AVERROR_INVALIDDATA;
  }
  if (FF_ARRAY_ELEMS(unique_file->mb_scan_index) < unique_file->mb_height) {
    av_log(unique_file->avctx, AV_LOG_ERROR,
           "mb_height too big (%d > %" SIZE_SPECIFIER ").\n",
           unique_file->mb_height, FF_ARRAY_ELEMS(unique_file->mb_scan_index));
    return AVERROR_INVALIDDATA;
  }
  sk = 0;
  while (unique_file->mb_height > sk) {
    unique_file->mb_scan_index[sk] = AV_RB32(buf + 0x170 + (sk << 2));
    ff_dlog(unique_file->avctx, "mb scan index %d, pos %d: %" PRIu32 "\n", sk,
            0x170 + (sk << 2), unique_file->mb_scan_index[sk]);
    if (env - unique_file->data_offset < unique_file->mb_scan_index[sk]) {
      av_log(unique_file->avctx, AV_LOG_ERROR,
             "invalid mb scan index (%" PRIu32 " vs %u).\n",
             unique_file->mb_scan_index[sk], env - unique_file->data_offset);
      return AVERROR_INVALIDDATA;
    }
    sk++;
  }
  return 0;
}