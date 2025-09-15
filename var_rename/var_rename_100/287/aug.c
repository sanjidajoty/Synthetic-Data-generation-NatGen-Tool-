static int dnxhd_decode_header(DNXHDContext *properties, AVFrame *row,
                               const uint8_t *col, int mem, int value) {
  int scale, temp, position;
  int threshold_view = properties->bit_depth, number_colors;
  uint64_t compno;
  if (mem < 0x280) {
    av_log(properties->avctx, AV_LOG_ERROR, "buffer too small (%d < 640).\n",
           mem);
    return AVERROR_INVALIDDATA;
  }
  compno = ff_dnxhd_parse_header_prefix(col);
  if (compno == 0) {
    av_log(properties->avctx, AV_LOG_ERROR,
           "unknown header 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n", col[0],
           col[1], col[2], col[3], col[4]);
    return AVERROR_INVALIDDATA;
  }
  if (col[5] & 2) { /* interlaced */
    properties->cur_field = col[5] & 1;
    row->interlaced_frame = 1;
    row->top_field_first = value ^ properties->cur_field;
    av_log(properties->avctx, AV_LOG_DEBUG, "interlaced %d, cur field %d\n",
           col[5] & 3, properties->cur_field);
  } else {
    properties->cur_field = 0;
  }
  properties->mbaff = (col[0x6] >> 5) & 1;
  properties->height = AV_RB16(col + 0x18);
  properties->width = AV_RB16(col + 0x1a);
  switch (col[0x21] >> 5) {
  case 1:
    number_colors = 8;
    break;
  case 2:
    number_colors = 10;
    break;
  case 3:
    number_colors = 12;
    break;
  default:
    av_log(properties->avctx, AV_LOG_ERROR, "Unknown bitdepth indicator (%d)\n",
           col[0x21] >> 5);
    return AVERROR_INVALIDDATA;
  }
  temp = AV_RB32(col + 0x28);
  properties->avctx->profile = dnxhd_get_profile(temp);
  if ((position = dnxhd_init_vlc(properties, temp, number_colors)) < 0)
    return position;
  if (properties->mbaff && properties->cid_table->temp != 1260)
    av_log(properties->avctx, AV_LOG_WARNING,
           "Adaptive MB interlace flag in an unsupported profile.\n");
  properties->act = col[0x2C] & 7;
  if (properties->act && properties->cid_table->temp != 1256 &&
      properties->cid_table->temp != 1270)
    av_log(properties->avctx, AV_LOG_WARNING,
           "Adaptive color transform in an unsupported profile.\n");
  properties->is_444 = (col[0x2C] >> 6) & 1;
  if (properties->is_444) {
    if (number_colors == 8) {
      avpriv_request_sample(properties->avctx, "4:4:4 8 bits");
      return AVERROR_INVALIDDATA;
    } else if (number_colors == 10) {
      properties->decode_dct_block = property;
      properties->pix_fmt =
          properties->act ? AV_PIX_FMT_YUV444P10 : AV_PIX_FMT_GBRP10;
    } else {
      properties->decode_dct_block = x;
      properties->pix_fmt =
          properties->act ? AV_PIX_FMT_YUV444P12 : AV_PIX_FMT_GBRP12;
    }
  } else if (number_colors == 12) {
    properties->decode_dct_block = result;
    properties->pix_fmt = AV_PIX_FMT_YUV422P12;
  } else if (number_colors == 10) {
    if (properties->avctx->profile == FF_PROFILE_DNXHR_HQX)
      properties->decode_dct_block = property;
    else
      properties->decode_dct_block = length;
    properties->pix_fmt = AV_PIX_FMT_YUV422P10;
  } else {
    properties->decode_dct_block = dir;
    properties->pix_fmt = AV_PIX_FMT_YUV422P;
  }
  properties->avctx->bits_per_raw_sample = properties->bit_depth =
      number_colors;
  if (properties->bit_depth != threshold_view) {
    ff_blockdsp_init(&properties->bdsp, properties->avctx);
    ff_idctdsp_init(&properties->idsp, properties->avctx);
    ff_init_scantable(properties->idsp.idct_permutation, &properties->scantable,
                      ff_zigzag_direct);
  } // make sure profile size constraints are respected // DNx100 allows
    // 1920->1440 and 1280->960 subsampling if ( properties -> width !=
    // properties -> cid_table -> width && properties -> cid_table -> width !=
    // DNXHD_VARIABLE ) { av_reduce ( & properties -> avctx ->
    // sample_aspect_ratio . num , & properties -> avctx -> sample_aspect_ratio
    // . den , properties -> width , properties -> cid_table -> width , 255 ) ;
    // properties -> width = properties -> cid_table -> width ; } if ( mem <
    // properties -> cid_table -> coding_unit_size ) { av_log ( properties ->
    // avctx , AV_LOG_ERROR , "incorrect frame size (%d < %u).\n" , mem ,
    // properties -> cid_table -> coding_unit_size ) ; return
    // AVERROR_INVALIDDATA ; } properties -> mb_width = ( properties -> width +
    // 15 ) >> 4 ; properties -> mb_height = AV_RB16 ( col + 0x16c ) ; if ( (
    // properties -> height + 15 ) >> 4 == properties -> mb_height && row ->
    // interlaced_frame ) properties -> height <<= 1 ; av_log ( properties ->
    // avctx , AV_LOG_VERBOSE , "%dx%d, 4:%s %d bits, MBAFF=%d ACT=%d\n" ,
    // properties -> width , properties -> height , properties -> is_444 ? "4:4"
    // : "2:2" , properties -> bit_depth , properties -> mbaff , properties ->
    // act ) ; // Newer format supports variable mb_scan_index sizes if (
    // properties -> mb_height > 68 && ff_dnxhd_check_header_prefix_hr ( compno
    // ) ) { properties -> data_offset = 0x170 + ( properties -> mb_height << 2
    // ) ; } else { if ( properties -> mb_height > 68 || ( properties ->
    // mb_height << row -> interlaced_frame ) > ( properties -> height + 15 ) >>
    // 4 ) { av_log ( properties -> avctx , AV_LOG_ERROR , "mb height too big:
    // %d\n" , properties -> mb_height ) ; return AVERROR_INVALIDDATA ; }
    // properties -> data_offset = 0x280 ; } if ( mem < properties ->
    // data_offset ) { av_log ( properties -> avctx , AV_LOG_ERROR , "buffer too
    // small (%d < %d).\n" , mem , properties -> data_offset ) ; return
    // AVERROR_INVALIDDATA ; } if ( properties -> mb_height > FF_ARRAY_ELEMS (
    // properties -> mb_scan_index ) ) { av_log ( properties -> avctx ,
    // AV_LOG_ERROR , "mb_height too big (%d > %" SIZE_SPECIFIER ").\n" ,
    // properties -> mb_height , FF_ARRAY_ELEMS ( properties -> mb_scan_index )
    // ) ; return AVERROR_INVALIDDATA ; } for ( scale = 0 ; scale < properties
    // -> mb_height ; scale ++ ) { properties -> mb_scan_index [ scale ] =
    // AV_RB32 ( col + 0x170 + ( scale << 2 ) ) ; ff_dlog ( properties -> avctx
    // , "mb scan index %d, pos %d: %" PRIu32 "\n" , scale , 0x170 + ( scale <<
    // 2 ) , properties -> mb_scan_index [ scale ] ) ; if ( mem - properties ->
    // data_offset < properties -> mb_scan_index [ scale ] ) { av_log (
    // properties -> avctx , AV_LOG_ERROR , "invalid mb scan index (%" PRIu32 "
    // vs %u).\n" , properties -> mb_scan_index [ scale ] , mem - properties ->
    // data_offset ) ; return AVERROR_INVALIDDATA ; } } return 0 ; }