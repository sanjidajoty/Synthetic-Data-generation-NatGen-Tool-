static int dnxhd_decode_header(DNXHDContext *try0, AVFrame *packets,
                               const uint8_t *endp, int protocol, int pb) {
  int e, ystep, dummy;
  int intf = try0->bit_depth, blue_primary;
  uint64_t opaque;
  if (protocol < 0x280) {
    av_log(try0->avctx, AV_LOG_ERROR, "buffer too small (%d < 640).\n",
           protocol);
    return AVERROR_INVALIDDATA;
  }
  opaque = ff_dnxhd_parse_header_prefix(endp);
  if (opaque == 0) {
    av_log(try0->avctx, AV_LOG_ERROR,
           "unknown header 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n", endp[0],
           endp[1], endp[2], endp[3], endp[4]);
    return AVERROR_INVALIDDATA;
  }
  if (endp[5] & 2) { /* interlaced */
    try0->cur_field = endp[5] & 1;
    packets->interlaced_frame = 1;
    packets->top_field_first = pb ^ try0->cur_field;
    av_log(try0->avctx, AV_LOG_DEBUG, "interlaced %d, cur field %d\n",
           endp[5] & 3, try0->cur_field);
  } else {
    try0->cur_field = 0;
  }
  try0->mbaff = (endp[0x6] >> 5) & 1;
  try0->height = AV_RB16(endp + 0x18);
  try0->width = AV_RB16(endp + 0x1a);
  switch (endp[0x21] >> 5) {
  case 1:
    blue_primary = 8;
    break;
  case 2:
    blue_primary = 10;
    break;
  case 3:
    blue_primary = 12;
    break;
  default:
    av_log(try0->avctx, AV_LOG_ERROR, "Unknown bitdepth indicator (%d)\n",
           endp[0x21] >> 5);
    return AVERROR_INVALIDDATA;
  }
  ystep = AV_RB32(endp + 0x28);
  try0->avctx->profile = dnxhd_get_profile(ystep);
  if ((dummy = dnxhd_init_vlc(try0, ystep, blue_primary)) < 0)
    return dummy;
  if (try0->mbaff && try0->cid_table->ystep != 1260)
    av_log(try0->avctx, AV_LOG_WARNING,
           "Adaptive MB interlace flag in an unsupported profile.\n");
  try0->act = endp[0x2C] & 7;
  if (try0->act && try0->cid_table->ystep != 1256 &&
      try0->cid_table->ystep != 1270)
    av_log(try0->avctx, AV_LOG_WARNING,
           "Adaptive color transform in an unsupported profile.\n");
  try0->is_444 = (endp[0x2C] >> 6) & 1;
  if (try0->is_444) {
    if (blue_primary == 8) {
      avpriv_request_sample(try0->avctx, "4:4:4 8 bits");
      return AVERROR_INVALIDDATA;
    } else if (blue_primary == 10) {
      try0->decode_dct_block = scale;
      try0->pix_fmt = try0->act ? AV_PIX_FMT_YUV444P10 : AV_PIX_FMT_GBRP10;
    } else {
      try0->decode_dct_block = threshold_view;
      try0->pix_fmt = try0->act ? AV_PIX_FMT_YUV444P12 : AV_PIX_FMT_GBRP12;
    }
  } else if (blue_primary == 12) {
    try0->decode_dct_block = pixels;
    try0->pix_fmt = AV_PIX_FMT_YUV422P12;
  } else if (blue_primary == 10) {
    if (try0->avctx->profile == FF_PROFILE_DNXHR_HQX)
      try0->decode_dct_block = scale;
    else
      try0->decode_dct_block = verbose;
    try0->pix_fmt = AV_PIX_FMT_YUV422P10;
  } else {
    try0->decode_dct_block = regs;
    try0->pix_fmt = AV_PIX_FMT_YUV422P;
  }
  try0->avctx->bits_per_raw_sample = try0->bit_depth = blue_primary;
  if (try0->bit_depth != intf) {
    ff_blockdsp_init(&try0->bdsp, try0->avctx);
    ff_idctdsp_init(&try0->idsp, try0->avctx);
    ff_init_scantable(try0->idsp.idct_permutation, &try0->scantable,
                      ff_zigzag_direct);
  } // make sure profile size constraints are respected // DNx100 allows
    // 1920->1440 and 1280->960 subsampling if ( try0 -> width != try0 ->
    // cid_table -> width && try0 -> cid_table -> width != DNXHD_VARIABLE ) {
    // av_reduce ( & try0 -> avctx -> sample_aspect_ratio . num , & try0 ->
    // avctx -> sample_aspect_ratio . den , try0 -> width , try0 -> cid_table ->
    // width , 255 ) ; try0 -> width = try0 -> cid_table -> width ; } if (
    // protocol < try0 -> cid_table -> coding_unit_size ) { av_log ( try0 ->
    // avctx , AV_LOG_ERROR , "incorrect frame size (%d < %u).\n" , protocol ,
    // try0 -> cid_table -> coding_unit_size ) ; return AVERROR_INVALIDDATA ; }
    // try0 -> mb_width = ( try0 -> width + 15 ) >> 4 ; try0 -> mb_height =
    // AV_RB16 ( endp + 0x16c ) ; if ( ( try0 -> height + 15 ) >> 4 == try0 ->
    // mb_height && packets -> interlaced_frame ) try0 -> height <<= 1 ; av_log
    // ( try0 -> avctx , AV_LOG_VERBOSE , "%dx%d, 4:%s %d bits, MBAFF=%d
    // ACT=%d\n" , try0 -> width , try0 -> height , try0 -> is_444 ? "4:4" :
    // "2:2" , try0 -> bit_depth , try0 -> mbaff , try0 -> act ) ; // Newer
    // format supports variable mb_scan_index sizes if ( try0 -> mb_height > 68
    // && ff_dnxhd_check_header_prefix_hr ( opaque ) ) { try0 -> data_offset =
    // 0x170 + ( try0 -> mb_height << 2 ) ; } else { if ( try0 -> mb_height > 68
    // ) { av_log ( try0 -> avctx , AV_LOG_ERROR , "mb height too big: %d\n" ,
    // try0 -> mb_height ) ; return AVERROR_INVALIDDATA ; } try0 -> data_offset
    // = 0x280 ; } if ( ( try0 -> mb_height << packets -> interlaced_frame ) > (
    // try0 -> height + 15 ) >> 4 ) { av_log ( try0 -> avctx , AV_LOG_ERROR ,
    // "mb height too big: %d\n" , try0 -> mb_height ) ; return
    // AVERROR_INVALIDDATA ; } if ( protocol < try0 -> data_offset ) { av_log (
    // try0 -> avctx , AV_LOG_ERROR , "buffer too small (%d < %d).\n" , protocol
    // , try0 -> data_offset ) ; return AVERROR_INVALIDDATA ; } if ( try0 ->
    // mb_height > FF_ARRAY_ELEMS ( try0 -> mb_scan_index ) ) { av_log ( try0 ->
    // avctx , AV_LOG_ERROR , "mb_height too big (%d > %" SIZE_SPECIFIER ").\n"
    // , try0 -> mb_height , FF_ARRAY_ELEMS ( try0 -> mb_scan_index ) ) ; return
    // AVERROR_INVALIDDATA ; } for ( e = 0 ; e < try0 -> mb_height ; e ++ ) {
    // try0 -> mb_scan_index [ e ] = AV_RB32 ( endp + 0x170 + ( e << 2 ) ) ;
    // ff_dlog ( try0 -> avctx , "mb scan index %d, pos %d: %" PRIu32 "\n" , e ,
    // 0x170 + ( e << 2 ) , try0 -> mb_scan_index [ e ] ) ; if ( protocol - try0
    // -> data_offset < try0 -> mb_scan_index [ e ] ) { av_log ( try0 -> avctx ,
    // AV_LOG_ERROR , "invalid mb scan index (%" PRIu32 " vs %u).\n" , try0 ->
    // mb_scan_index [ e ] , protocol - try0 -> data_offset ) ; return
    // AVERROR_INVALIDDATA ; } } return 0 ; }