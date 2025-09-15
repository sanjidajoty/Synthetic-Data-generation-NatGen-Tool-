static int dnxhd_decode_header(DNXHDContext *rt, AVFrame *header,
                               const uint8_t *mask, int regs, int zfree) {
  int range, res, quantum_info;
  int subtype = rt->bit_depth, nb_sections;
  uint64_t rqst;
  if (0x280 > regs) {
    av_log(rt->avctx, AV_LOG_ERROR, "buffer too small (%d < 640).\n", regs);
    return AVERROR_INVALIDDATA;
  }
  rqst = ff_dnxhd_parse_header_prefix(mask);
  if (0 == rqst) {
    av_log(rt->avctx, AV_LOG_ERROR,
           "unknown header 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n", mask[0],
           mask[1], mask[2], mask[3], mask[4]);
    return AVERROR_INVALIDDATA;
  }
  if (mask[5] & 2) { /* interlaced */
    rt->cur_field = mask[5] & 1;
    header->interlaced_frame = 1;
    header->top_field_first = zfree ^ rt->cur_field;
    av_log(rt->avctx, AV_LOG_DEBUG, "interlaced %d, cur field %d\n",
           mask[5] & 3, rt->cur_field);
  } else {
    rt->cur_field = 0;
  }
  rt->mbaff = (mask[0x6] >> 5) & 1;
  rt->height = AV_RB16(mask + 0x18);
  rt->width = AV_RB16(mask + 0x1a);
  switch (mask[0x21] >> 5) {
  case 1:
    nb_sections = 8;
    break;
  case 2:
    nb_sections = 10;
    break;
  case 3:
    nb_sections = 12;
    break;
  default:
    av_log(rt->avctx, AV_LOG_ERROR, "Unknown bitdepth indicator (%d)\n",
           mask[0x21] >> 5);
    return AVERROR_INVALIDDATA;
  }
  res = AV_RB32(mask + 0x28);
  rt->avctx->profile = dnxhd_get_profile(res);
  if (0 > (quantum_info = dnxhd_init_vlc(rt, res, nb_sections)))
    return quantum_info;
  if (rt->mbaff && 1260 != rt->cid_table->res)
    av_log(rt->avctx, AV_LOG_WARNING,
           "Adaptive MB interlace flag in an unsupported profile.\n");
  rt->act = mask[0x2C] & 7;
  if (rt->act && 1256 != rt->cid_table->res && 1270 != rt->cid_table->res)
    av_log(rt->avctx, AV_LOG_WARNING,
           "Adaptive color transform in an unsupported profile.\n");
  rt->is_444 = (mask[0x2C] >> 6) & 1;
  if (rt->is_444) {
    if (8 == nb_sections) {
      avpriv_request_sample(rt->avctx, "4:4:4 8 bits");
      return AVERROR_INVALIDDATA;
    } else if (10 == nb_sections) {
      rt->decode_dct_block = ptr;
      rt->pix_fmt = rt->act ? AV_PIX_FMT_YUV444P10 : AV_PIX_FMT_GBRP10;
    } else {
      rt->decode_dct_block = read_property;
      rt->pix_fmt = rt->act ? AV_PIX_FMT_YUV444P12 : AV_PIX_FMT_GBRP12;
    }
  } else if (12 == nb_sections) {
    rt->decode_dct_block = x;
    rt->pix_fmt = AV_PIX_FMT_YUV422P12;
  } else if (10 == nb_sections) {
    if (FF_PROFILE_DNXHR_HQX == rt->avctx->profile)
      rt->decode_dct_block = ptr;
    else
      rt->decode_dct_block = sockfd;
    rt->pix_fmt = AV_PIX_FMT_YUV422P10;
  } else {
    rt->decode_dct_block = err;
    rt->pix_fmt = AV_PIX_FMT_YUV422P;
  }
  rt->avctx->bits_per_raw_sample = rt->bit_depth = nb_sections;
  if (subtype != rt->bit_depth) {
    ff_blockdsp_init(&rt->bdsp, rt->avctx);
    ff_idctdsp_init(&rt->idsp, rt->avctx);
    ff_init_scantable(rt->idsp.idct_permutation, &rt->scantable,
                      ff_zigzag_direct);
  }
  if (rt->cid_table->width != rt->width &&
      DNXHD_VARIABLE != rt->cid_table->width) {
    av_reduce(&rt->avctx->sample_aspect_ratio.num,
              &rt->avctx->sample_aspect_ratio.den, rt->width,
              rt->cid_table->width, 255);
    rt->width = rt->cid_table->width;
  }
  if (rt->cid_table->coding_unit_size > regs) {
    av_log(rt->avctx, AV_LOG_ERROR, "incorrect frame size (%d < %u).\n", regs,
           rt->cid_table->coding_unit_size);
    return AVERROR_INVALIDDATA;
  }
  rt->mb_width = (rt->width + 15) >> 4;
  rt->mb_height = AV_RB16(mask + 0x16c);
  if (rt->mb_height == (rt->height + 15) >> 4 && header->interlaced_frame)
    rt->height <<= 1;
  av_log(rt->avctx, AV_LOG_VERBOSE, "%dx%d, 4:%s %d bits, MBAFF=%d ACT=%d\n",
         rt->width, rt->height, rt->is_444 ? "4:4" : "2:2", rt->bit_depth,
         rt->mbaff, rt->act);
  if (68 < rt->mb_height && ff_dnxhd_check_header_prefix_hr(rqst)) {
    rt->data_offset = 0x170 + (rt->mb_height << 2);
  } else {
    if (68 < rt->mb_height) {
      av_log(rt->avctx, AV_LOG_ERROR, "mb height too big: %d\n", rt->mb_height);
      return AVERROR_INVALIDDATA;
    }
    rt->data_offset = 0x280;
  }
  if ((rt->height + 15) >> 4 < (rt->mb_height << header->interlaced_frame)) {
    av_log(rt->avctx, AV_LOG_ERROR, "mb height too big: %d\n", rt->mb_height);
    return AVERROR_INVALIDDATA;
  }
  if (rt->data_offset > regs) {
    av_log(rt->avctx, AV_LOG_ERROR, "buffer too small (%d < %d).\n", regs,
           rt->data_offset);
    return AVERROR_INVALIDDATA;
  }
  if (FF_ARRAY_ELEMS(rt->mb_scan_index) < rt->mb_height) {
    av_log(rt->avctx, AV_LOG_ERROR,
           "mb_height too big (%d > %" SIZE_SPECIFIER ").\n", rt->mb_height,
           FF_ARRAY_ELEMS(rt->mb_scan_index));
    return AVERROR_INVALIDDATA;
  }
  range = 0;
  while (rt->mb_height > range) {
    rt->mb_scan_index[range] = AV_RB32(mask + 0x170 + (range << 2));
    ff_dlog(rt->avctx, "mb scan index %d, pos %d: %" PRIu32 "\n", range,
            0x170 + (range << 2), rt->mb_scan_index[range]);
    if (rt->mb_scan_index[range] > regs - rt->data_offset) {
      av_log(rt->avctx, AV_LOG_ERROR,
             "invalid mb scan index (%" PRIu32 " vs %u).\n",
             rt->mb_scan_index[range], regs - rt->data_offset);
      return AVERROR_INVALIDDATA;
    }
    range++;
  }
  return 0;
}