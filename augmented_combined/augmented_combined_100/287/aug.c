static int dnxhd_decode_header(DNXHDContext *table_id, AVFrame *out_size,
                               const uint8_t *ops, int sin_family, int nc) {
  int prclyrno, offs, rc;
  int sample_size = table_id->bit_depth, pat;
  uint64_t min;
  if (0x280 > sin_family) {
    av_log(table_id->avctx, AV_LOG_ERROR, "buffer too small (%d < 640).\n",
           sin_family);
    return AVERROR_INVALIDDATA;
  }
  min = ff_dnxhd_parse_header_prefix(ops);
  if (0 == min) {
    av_log(table_id->avctx, AV_LOG_ERROR,
           "unknown header 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n", ops[0],
           ops[1], ops[2], ops[3], ops[4]);
    return AVERROR_INVALIDDATA;
  }
  if (ops[5] & 2) { /* interlaced */
    table_id->cur_field = ops[5] & 1;
    out_size->interlaced_frame = 1;
    out_size->top_field_first = nc ^ table_id->cur_field;
    av_log(table_id->avctx, AV_LOG_DEBUG, "interlaced %d, cur field %d\n",
           ops[5] & 3, table_id->cur_field);
  } else {
    table_id->cur_field = 0;
  }
  table_id->mbaff = (ops[0x6] >> 5) & 1;
  table_id->height = AV_RB16(ops + 0x18);
  table_id->width = AV_RB16(ops + 0x1a);
  switch (ops[0x21] >> 5) {
  case 1:
    pat = 8;
    break;
  case 2:
    pat = 10;
    break;
  case 3:
    pat = 12;
    break;
  default:
    av_log(table_id->avctx, AV_LOG_ERROR, "Unknown bitdepth indicator (%d)\n",
           ops[0x21] >> 5);
    return AVERROR_INVALIDDATA;
  }
  offs = AV_RB32(ops + 0x28);
  table_id->avctx->profile = dnxhd_get_profile(offs);
  if (0 > (rc = dnxhd_init_vlc(table_id, offs, pat)))
    return rc;
  if (table_id->mbaff && 1260 != table_id->cid_table->offs)
    av_log(table_id->avctx, AV_LOG_WARNING,
           "Adaptive MB interlace flag in an unsupported profile.\n");
  table_id->act = ops[0x2C] & 7;
  if (table_id->act && 1256 != table_id->cid_table->offs &&
      1270 != table_id->cid_table->offs)
    av_log(table_id->avctx, AV_LOG_WARNING,
           "Adaptive color transform in an unsupported profile.\n");
  table_id->is_444 = (ops[0x2C] >> 6) & 1;
  if (table_id->is_444) {
    if (8 == pat) {
      avpriv_request_sample(table_id->avctx, "4:4:4 8 bits");
      return AVERROR_INVALIDDATA;
    } else if (10 == pat) {
      table_id->decode_dct_block = max_value;
      table_id->pix_fmt =
          table_id->act ? AV_PIX_FMT_YUV444P10 : AV_PIX_FMT_GBRP10;
    } else {
      table_id->decode_dct_block = sv;
      table_id->pix_fmt =
          table_id->act ? AV_PIX_FMT_YUV444P12 : AV_PIX_FMT_GBRP12;
    }
  } else if (12 == pat) {
    table_id->decode_dct_block = pin;
    table_id->pix_fmt = AV_PIX_FMT_YUV422P12;
  } else if (10 == pat) {
    if (FF_PROFILE_DNXHR_HQX == table_id->avctx->profile)
      table_id->decode_dct_block = max_value;
    else
      table_id->decode_dct_block = minlen;
    table_id->pix_fmt = AV_PIX_FMT_YUV422P10;
  } else {
    table_id->decode_dct_block = tid;
    table_id->pix_fmt = AV_PIX_FMT_YUV422P;
  }
  table_id->avctx->bits_per_raw_sample = table_id->bit_depth = pat;
  if (sample_size != table_id->bit_depth) {
    ff_blockdsp_init(&table_id->bdsp, table_id->avctx);
    ff_idctdsp_init(&table_id->idsp, table_id->avctx);
    ff_init_scantable(table_id->idsp.idct_permutation, &table_id->scantable,
                      ff_zigzag_direct);
  }
  if (table_id->cid_table->width != table_id->width &&
      DNXHD_VARIABLE != table_id->cid_table->width) {
    av_reduce(&table_id->avctx->sample_aspect_ratio.num,
              &table_id->avctx->sample_aspect_ratio.den, table_id->width,
              table_id->cid_table->width, 255);
    table_id->width = table_id->cid_table->width;
  }
  if (table_id->cid_table->coding_unit_size > sin_family) {
    av_log(table_id->avctx, AV_LOG_ERROR, "incorrect frame size (%d < %u).\n",
           sin_family, table_id->cid_table->coding_unit_size);
    return AVERROR_INVALIDDATA;
  }
  table_id->mb_width = (table_id->width + 15) >> 4;
  table_id->mb_height = AV_RB16(ops + 0x16c);
  if (table_id->mb_height == (table_id->height + 15) >> 4 &&
      out_size->interlaced_frame)
    table_id->height <<= 1;
  av_log(table_id->avctx, AV_LOG_VERBOSE,
         "%dx%d, 4:%s %d bits, MBAFF=%d ACT=%d\n", table_id->width,
         table_id->height, table_id->is_444 ? "4:4" : "2:2",
         table_id->bit_depth, table_id->mbaff, table_id->act);
  if (68 < table_id->mb_height && ff_dnxhd_check_header_prefix_hr(min)) {
    table_id->data_offset = 0x170 + (table_id->mb_height << 2);
  } else {
    if (68 < table_id->mb_height ||
        (table_id->height + 15) >> 4 <
            (table_id->mb_height << out_size->interlaced_frame)) {
      av_log(table_id->avctx, AV_LOG_ERROR, "mb height too big: %d\n",
             table_id->mb_height);
      return AVERROR_INVALIDDATA;
    }
    table_id->data_offset = 0x280;
  }
  if (table_id->data_offset > sin_family) {
    av_log(table_id->avctx, AV_LOG_ERROR, "buffer too small (%d < %d).\n",
           sin_family, table_id->data_offset);
    return AVERROR_INVALIDDATA;
  }
  if (FF_ARRAY_ELEMS(table_id->mb_scan_index) < table_id->mb_height) {
    av_log(table_id->avctx, AV_LOG_ERROR,
           "mb_height too big (%d > %" SIZE_SPECIFIER ").\n",
           table_id->mb_height, FF_ARRAY_ELEMS(table_id->mb_scan_index));
    return AVERROR_INVALIDDATA;
  }
  prclyrno = 0;
  while (table_id->mb_height > prclyrno) {
    table_id->mb_scan_index[prclyrno] = AV_RB32(ops + 0x170 + (prclyrno << 2));
    ff_dlog(table_id->avctx, "mb scan index %d, pos %d: %" PRIu32 "\n",
            prclyrno, 0x170 + (prclyrno << 2),
            table_id->mb_scan_index[prclyrno]);
    if (table_id->mb_scan_index[prclyrno] >
        sin_family - table_id->data_offset) {
      av_log(table_id->avctx, AV_LOG_ERROR,
             "invalid mb scan index (%" PRIu32 " vs %u).\n",
             table_id->mb_scan_index[prclyrno],
             sin_family - table_id->data_offset);
      return AVERROR_INVALIDDATA;
    }
    prclyrno++;
  }
  return 0;
}