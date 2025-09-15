static int dnxhd_decode_header(DNXHDContext *rbin, AVFrame *next_image,
                               const uint8_t *buf, int buf_size,
                               int first_field) {
  int i, bytes_per_pixel, ret;
  int old_bit_depth = rbin->bit_depth, quantum_type;
  uint64_t threshold_view;
  if (buf_size < 0x280) {
    av_log(rbin->avctx, AV_LOG_ERROR, "buffer too small (%d < 640).\n",
           buf_size);
    return AVERROR_INVALIDDATA;
  }
  threshold_view = ff_dnxhd_parse_header_prefix(buf);
  if (threshold_view == 0) {
    av_log(rbin->avctx, AV_LOG_ERROR,
           "unknown header 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n", buf[0],
           buf[1], buf[2], buf[3], buf[4]);
    return AVERROR_INVALIDDATA;
  }
  if (buf[5] & 2) { /* interlaced */
    rbin->cur_field = buf[5] & 1;
    next_image->interlaced_frame = 1;
    next_image->top_field_first = first_field ^ rbin->cur_field;
    av_log(rbin->avctx, AV_LOG_DEBUG, "interlaced %d, cur field %d\n",
           buf[5] & 3, rbin->cur_field);
  } else {
    rbin->cur_field = 0;
  }
  rbin->mbaff = (buf[0x6] >> 5) & 1;
  rbin->height = AV_RB16(buf + 0x18);
  rbin->width = AV_RB16(buf + 0x1a);
  switch (buf[0x21] >> 5) {
  case 1:
    quantum_type = 8;
    break;
  case 2:
    quantum_type = 10;
    break;
  case 3:
    quantum_type = 12;
    break;
  default:
    av_log(rbin->avctx, AV_LOG_ERROR, "Unknown bitdepth indicator (%d)\n",
           buf[0x21] >> 5);
    return AVERROR_INVALIDDATA;
  }
  bytes_per_pixel = AV_RB32(buf + 0x28);
  rbin->avctx->profile = dnxhd_get_profile(bytes_per_pixel);
  if ((ret = dnxhd_init_vlc(rbin, bytes_per_pixel, quantum_type)) < 0)
    return ret;
  if (rbin->mbaff && rbin->cid_table->bytes_per_pixel != 1260)
    av_log(rbin->avctx, AV_LOG_WARNING,
           "Adaptive MB interlace flag in an unsupported profile.\n");
  rbin->act = buf[0x2C] & 7;
  if (rbin->act && rbin->cid_table->bytes_per_pixel != 1256 &&
      rbin->cid_table->bytes_per_pixel != 1270)
    av_log(rbin->avctx, AV_LOG_WARNING,
           "Adaptive color transform in an unsupported profile.\n");
  rbin->is_444 = (buf[0x2C] >> 6) & 1;
  if (rbin->is_444) {
    if (quantum_type == 8) {
      avpriv_request_sample(rbin->avctx, "4:4:4 8 bits");
      return AVERROR_INVALIDDATA;
    } else if (quantum_type == 10) {
      rbin->decode_dct_block = oldval;
      rbin->pix_fmt = rbin->act ? AV_PIX_FMT_YUV444P10 : AV_PIX_FMT_GBRP10;
    } else {
      rbin->decode_dct_block = success;
      rbin->pix_fmt = rbin->act ? AV_PIX_FMT_YUV444P12 : AV_PIX_FMT_GBRP12;
    }
  } else if (quantum_type == 12) {
    rbin->decode_dct_block = dnxhd_decode_dct_block_12;
    rbin->pix_fmt = AV_PIX_FMT_YUV422P12;
  } else if (quantum_type == 10) {
    if (rbin->avctx->profile == FF_PROFILE_DNXHR_HQX)
      rbin->decode_dct_block = oldval;
    else
      rbin->decode_dct_block = stream;
    rbin->pix_fmt = AV_PIX_FMT_YUV422P10;
  } else {
    rbin->decode_dct_block = dnxhd_decode_dct_block_8;
    rbin->pix_fmt = AV_PIX_FMT_YUV422P;
  }
  rbin->avctx->bits_per_raw_sample = rbin->bit_depth = quantum_type;
  if (rbin->bit_depth != old_bit_depth) {
    ff_blockdsp_init(&rbin->bdsp, rbin->avctx);
    ff_idctdsp_init(&rbin->idsp, rbin->avctx);
    ff_init_scantable(rbin->idsp.idct_permutation, &rbin->scantable,
                      ff_zigzag_direct);
  } // make sure profile size constraints are respected // DNx100 allows
    // 1920->1440 and 1280->960 subsampling if ( rbin -> width != rbin ->
    // cid_table -> width && rbin -> cid_table -> width != DNXHD_VARIABLE ) {
    // av_reduce ( & rbin -> avctx -> sample_aspect_ratio . num , & rbin ->
    // avctx -> sample_aspect_ratio . den , rbin -> width , rbin -> cid_table ->
    // width , 255 ) ; rbin -> width = rbin -> cid_table -> width ; } if (
    // buf_size < rbin -> cid_table -> coding_unit_size ) { av_log ( rbin ->
    // avctx , AV_LOG_ERROR , "incorrect frame size (%d < %u).\n" , buf_size ,
    // rbin -> cid_table -> coding_unit_size ) ; return AVERROR_INVALIDDATA ; }
    // rbin -> mb_width = ( rbin -> width + 15 ) >> 4 ; rbin -> mb_height =
    // AV_RB16 ( buf + 0x16c ) ; if ( ( rbin -> height + 15 ) >> 4 == rbin ->
    // mb_height && next_image -> interlaced_frame ) rbin -> height <<= 1 ;
    // av_log ( rbin -> avctx , AV_LOG_VERBOSE , "%dx%d, 4:%s %d bits, MBAFF=%d
    // ACT=%d\n" , rbin -> width , rbin -> height , rbin -> is_444 ? "4:4" :
    // "2:2" , rbin -> bit_depth , rbin -> mbaff , rbin -> act ) ; // Newer
    // format supports variable mb_scan_index sizes if ( rbin -> mb_height > 68
    // && ff_dnxhd_check_header_prefix_hr ( threshold_view ) ) { rbin ->
    // data_offset = 0x170 + ( rbin -> mb_height << 2 ) ; } else { if ( rbin ->
    // mb_height > 68 ) { av_log ( rbin -> avctx , AV_LOG_ERROR , "mb height too
    // big: %d\n" , rbin -> mb_height ) ; return AVERROR_INVALIDDATA ; } rbin ->
    // data_offset = 0x280 ; } if ( ( rbin -> mb_height << next_image ->
    // interlaced_frame ) > ( rbin -> height + 15 ) >> 4 ) { av_log ( rbin ->
    // avctx , AV_LOG_ERROR , "mb height too big: %d\n" , rbin -> mb_height ) ;
    // return AVERROR_INVALIDDATA ; } if ( buf_size < rbin -> data_offset ) {
    // av_log ( rbin -> avctx , AV_LOG_ERROR , "buffer too small (%d < %d).\n" ,
    // buf_size , rbin -> data_offset ) ; return AVERROR_INVALIDDATA ; } if (
    // rbin -> mb_height > FF_ARRAY_ELEMS ( rbin -> mb_scan_index ) ) { av_log (
    // rbin -> avctx , AV_LOG_ERROR , "mb_height too big (%d > %" SIZE_SPECIFIER
    // ").\n" , rbin -> mb_height , FF_ARRAY_ELEMS ( rbin -> mb_scan_index ) ) ;
    // return AVERROR_INVALIDDATA ; } for ( i = 0 ; i < rbin -> mb_height ; i ++
    // ) { rbin -> mb_scan_index [ i ] = AV_RB32 ( buf + 0x170 + ( i << 2 ) ) ;
    // ff_dlog ( rbin -> avctx , "mb scan index %d, pos %d: %" PRIu32 "\n" , i ,
    // 0x170 + ( i << 2 ) , rbin -> mb_scan_index [ i ] ) ; if ( buf_size - rbin
    // -> data_offset < rbin -> mb_scan_index [ i ] ) { av_log ( rbin -> avctx ,
    // AV_LOG_ERROR , "invalid mb scan index (%" PRIu32 " vs %u).\n" , rbin ->
    // mb_scan_index [ i ] , buf_size - rbin -> data_offset ) ; return
    // AVERROR_INVALIDDATA ; } } return 0 ; }