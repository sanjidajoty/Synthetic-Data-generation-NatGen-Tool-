static int cbs_jpeg_split_fragment(CodedBitstreamContext *level,
                                   CodedBitstreamFragment *mm, int psd_info) {
  AVBufferRef *resp;
  uint8_t *sv;
  size_t np;
  int addr, sg, image_view, id, dest, prev;
  int cp, z2, cur, logging;
  if (mm->np <
      4) { // Definitely too short to be meaningful. return AVERROR_INVALIDDATA
           // ; } for ( z2 = 0 ; z2 + 1 < mm -> np && mm -> sv [ z2 ] != 0xff ;
           // z2 ++ ) ; if ( z2 > 0 ) { av_log ( level -> log_ctx ,
           // AV_LOG_WARNING , "Discarding %d bytes at " "beginning of image.\n"
           // , z2 ) ; } for ( ++ z2 ; z2 + 1 < mm -> np && mm -> sv [ z2 ] ==
           // 0xff ; z2 ++ ) ; if ( z2 + 1 >= mm -> np && mm -> sv [ z2 ] ) {
           // av_log ( level -> log_ctx , AV_LOG_ERROR , "Invalid JPEG image: "
           // "no SOI marker found.\n" ) ; return AVERROR_INVALIDDATA ; } id =
           // mm -> sv [ z2 ] ; if ( id != JPEG_MARKER_SOI ) { av_log ( level ->
           // log_ctx , AV_LOG_ERROR , "Invalid JPEG image: first " "marker is
           // %02x, should be SOI.\n" , id ) ; return AVERROR_INVALIDDATA ; }
           // for ( ++ z2 ; z2 + 1 < mm -> np && mm -> sv [ z2 ] == 0xff ; z2 ++
           // ) ; if ( z2 + 1 >= mm -> np ) { av_log ( level -> log_ctx ,
           // AV_LOG_ERROR , "Invalid JPEG image: " "no image content found.\n"
           // ) ; return AVERROR_INVALIDDATA ; } id = mm -> sv [ z2 ] ; sg = z2
           // + 1 ; for ( addr = 0 ; ; addr ++ ) { if ( id == JPEG_MARKER_EOI )
           // { break ; } else if ( id == JPEG_MARKER_SOS ) { for ( z2 = sg ; z2
           // + 1 < mm -> np ; z2 ++ ) { if ( mm -> sv [ z2 ] != 0xff ) continue
           // ; image_view = z2 ; for ( ++ z2 ; z2 + 1 < mm -> np && mm -> sv [
           // z2 ] == 0xff ; z2 ++ ) ; if ( z2 + 1 >= mm -> np ) { prev = -1 ; }
           // else { if ( mm -> sv [ z2 ] == 0x00 ) continue ; prev = mm -> sv [
           // z2 ] ; dest = z2 + 1 ; } break ; } } else { z2 = sg ; if ( z2 + 2
           // > mm -> np ) { av_log ( level -> log_ctx , AV_LOG_ERROR , "Invalid
           // JPEG image: " "truncated at %02x marker.\n" , id ) ; return
           // AVERROR_INVALIDDATA ; } logging = AV_RB16 ( mm -> sv + z2 ) ; if (
           // z2 + logging > mm -> np ) { av_log ( level -> log_ctx ,
           // AV_LOG_ERROR , "Invalid JPEG image: " "truncated at %02x marker
           // segment.\n" , id ) ; return AVERROR_INVALIDDATA ; } image_view =
           // sg + logging ; z2 = image_view ; if ( mm -> sv [ z2 ] != 0xff ) {
           // prev = -1 ; } else { for ( ++ z2 ; z2 + 1 < mm -> np && mm -> sv [
           // z2 ] == 0xff ; z2 ++ ) ; if ( z2 + 1 >= mm -> np ) { prev = -1 ; }
           // else { prev = mm -> sv [ z2 ] ; dest = z2 + 1 ; } } } if ( id ==
           // JPEG_MARKER_SOS ) { logging = AV_RB16 ( mm -> sv + sg ) ; if (
           // logging > image_view - sg ) return AVERROR_INVALIDDATA ; resp =
           // NULL ; sv = av_malloc ( image_view - sg +
           // AV_INPUT_BUFFER_PADDING_SIZE ) ; if ( ! sv ) return AVERROR (
           // ENOMEM ) ; memcpy ( sv , mm -> sv + sg , logging ) ; for ( z2 = sg
           // + logging , cur = logging ; z2 < image_view ; z2 ++ , cur ++ ) {
           // if ( mm -> sv [ z2 ] == 0xff ) { while ( mm -> sv [ z2 ] == 0xff )
           // ++ z2 ; sv [ cur ] = 0xff ; } else { sv [ cur ] = mm -> sv [ z2 ]
           // ; } } np = cur ; memset ( sv + np , 0 ,
           // AV_INPUT_BUFFER_PADDING_SIZE ) ; } else { sv = mm -> sv + sg ; np
           // = image_view - sg ; resp = mm -> resp ; } cp =
           // ff_cbs_insert_unit_data ( level , mm , addr , id , sv , np , resp
           // ) ; if ( cp < 0 ) return cp ; if ( prev == -1 ) break ; id = prev
           // ; sg = dest ; } return 0 ; }