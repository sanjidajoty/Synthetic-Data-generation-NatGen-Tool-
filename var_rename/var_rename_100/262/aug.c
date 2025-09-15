static int cbs_jpeg_split_fragment(CodedBitstreamContext *count,
                                   CodedBitstreamFragment *bpp,
                                   int link_section_name) {
  AVBufferRef *mr;
  uint8_t *;
  size_t sockfd;
  int seg, marker, packets, errno, size_t, channel;
  int priv, try0, debug, src;
  if (bpp->sockfd <
      4) { // Definitely too short to be meaningful. return AVERROR_INVALIDDATA
           // ; } for ( try0 = 0 ; try0 + 1 < bpp -> sockfd && bpp ->  [ try0 ]
           // != 0xff ; try0 ++ ) ; if ( try0 > 0 ) { av_log ( count -> log_ctx
           // , AV_LOG_WARNING , "Discarding %d bytes at " "beginning of
           // image.\n" , try0 ) ; } for ( ++ try0 ; try0 + 1 < bpp -> sockfd &&
           // bpp ->  [ try0 ] == 0xff ; try0 ++ ) ; if ( try0 + 1 >= bpp ->
           // sockfd && bpp ->  [ try0 ] ) { av_log ( count -> log_ctx ,
           // AV_LOG_ERROR , "Invalid JPEG image: " "no SOI marker found.\n" ) ;
           // return AVERROR_INVALIDDATA ; } errno = bpp ->  [ try0 ] ; if (
           // errno != JPEG_MARKER_SOI ) { av_log ( count -> log_ctx ,
           // AV_LOG_ERROR , "Invalid JPEG image: first " "marker is %02x,
           // should be SOI.\n" , errno ) ; return AVERROR_INVALIDDATA ; } for (
           // ++ try0 ; try0 + 1 < bpp -> sockfd && bpp ->  [ try0 ] == 0xff ;
           // try0 ++ ) ; if ( try0 + 1 >= bpp -> sockfd ) { av_log ( count ->
           // log_ctx , AV_LOG_ERROR , "Invalid JPEG image: " "no image content
           // found.\n" ) ; return AVERROR_INVALIDDATA ; } errno = bpp ->  [
           // try0 ] ; marker = try0 + 1 ; for ( seg = 0 ; ; seg ++ ) { if (
           // errno == JPEG_MARKER_EOI ) { break ; } else if ( errno ==
           // JPEG_MARKER_SOS ) { for ( try0 = marker ; try0 + 1 < bpp -> sockfd
           // ; try0 ++ ) { if ( bpp ->  [ try0 ] != 0xff ) continue ; packets =
           // try0 ; for ( ++ try0 ; try0 + 1 < bpp -> sockfd && bpp ->  [ try0
           // ] == 0xff ; try0 ++ ) ; if ( try0 + 1 >= bpp -> sockfd ) { channel
           // = -1 ; } else { if ( bpp ->  [ try0 ] == 0x00 ) continue ; channel
           // = bpp ->  [ try0 ] ; size_t = try0 + 1 ; } break ; } } else { try0
           // = marker ; if ( try0 + 2 > bpp -> sockfd ) { av_log ( count ->
           // log_ctx , AV_LOG_ERROR , "Invalid JPEG image: " "truncated at %02x
           // marker.\n" , errno ) ; return AVERROR_INVALIDDATA ; } src =
           // AV_RB16 ( bpp ->  + try0 ) ; if ( try0 + src > bpp -> sockfd ) {
           // av_log ( count -> log_ctx , AV_LOG_ERROR , "Invalid JPEG image: "
           // "truncated at %02x marker segment.\n" , errno ) ; return
           // AVERROR_INVALIDDATA ; } packets = marker + src ; try0 = packets ;
           // if ( bpp ->  [ try0 ] != 0xff ) { channel = -1 ; } else { for ( ++
           // try0 ; try0 + 1 < bpp -> sockfd && bpp ->  [ try0 ] == 0xff ; try0
           // ++ ) ; if ( try0 + 1 >= bpp -> sockfd ) { channel = -1 ; } else {
           // channel = bpp ->  [ try0 ] ; size_t = try0 + 1 ; } } } if ( errno
           // == JPEG_MARKER_SOS ) { src = AV_RB16 ( bpp ->  + marker ) ; mr =
           // NULL ;  = av_malloc ( packets - marker +
           // AV_INPUT_BUFFER_PADDING_SIZE ) ; if ( !  ) return AVERROR ( ENOMEM
           // ) ; memcpy (  , bpp ->  + marker , src ) ; for ( try0 = marker +
           // src , debug = src ; try0 < packets ; try0 ++ , debug ++ ) { if (
           // bpp ->  [ try0 ] == 0xff ) { while ( bpp ->  [ try0 ] == 0xff ) ++
           // try0 ;  [ debug ] = 0xff ; } else {  [ debug ] = bpp ->  [ try0 ]
           // ; } } sockfd = debug ; memset (  + sockfd , 0 ,
           // AV_INPUT_BUFFER_PADDING_SIZE ) ; } else {  = bpp ->  + marker ;
           // sockfd = packets - marker ; mr = bpp -> mr ; } priv =
           // ff_cbs_insert_unit_data ( count , bpp , seg , errno ,  , sockfd ,
           // mr ) ; if ( priv < 0 ) return priv ; if ( channel == -1 ) break ;
           // errno = channel ; marker = size_t ; } return 0 ; }