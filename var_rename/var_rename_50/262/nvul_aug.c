static int cbs_jpeg_split_fragment(CodedBitstreamContext *ctx,
                                   CodedBitstreamFragment *user_nodemask,
                                   int header) {
  AVBufferRef *plane;
  uint8_t *attr;
  size_t data_size;
  int unit, start, end, sgnd, next_start, next_marker;
  int sign, rec, runes, rt;
  if (user_nodemask->data_size <
      4) { // Definitely too short to be meaningful. return AVERROR_INVALIDDATA
           // ; } for ( rec = 0 ; rec + 1 < user_nodemask -> data_size &&
           // user_nodemask -> attr [ rec ] != 0xff ; rec ++ ) ; if ( rec > 0 )
           // { av_log ( ctx -> log_ctx , AV_LOG_WARNING , "Discarding %d bytes
           // at " "beginning of image.\n" , rec ) ; } for ( ++ rec ; rec + 1 <
           // user_nodemask -> data_size && user_nodemask -> attr [ rec ] ==
           // 0xff ; rec ++ ) ; if ( rec + 1 >= user_nodemask -> data_size &&
           // user_nodemask -> attr [ rec ] ) { av_log ( ctx -> log_ctx ,
           // AV_LOG_ERROR , "Invalid JPEG image: " "no SOI marker found.\n" ) ;
           // return AVERROR_INVALIDDATA ; } sgnd = user_nodemask -> attr [ rec
           // ] ; if ( sgnd != JPEG_MARKER_SOI ) { av_log ( ctx -> log_ctx ,
           // AV_LOG_ERROR , "Invalid JPEG image: first " "marker is %02x,
           // should be SOI.\n" , sgnd ) ; return AVERROR_INVALIDDATA ; } for (
           // ++ rec ; rec + 1 < user_nodemask -> data_size && user_nodemask ->
           // attr [ rec ] == 0xff ; rec ++ ) ; if ( rec + 1 >= user_nodemask ->
           // data_size ) { av_log ( ctx -> log_ctx , AV_LOG_ERROR , "Invalid
           // JPEG image: " "no image content found.\n" ) ; return
           // AVERROR_INVALIDDATA ; } sgnd = user_nodemask -> attr [ rec ] ;
           // start = rec + 1 ; for ( unit = 0 ; ; unit ++ ) { if ( sgnd ==
           // JPEG_MARKER_EOI ) { break ; } else if ( sgnd == JPEG_MARKER_SOS )
           // { for ( rec = start ; rec + 1 < user_nodemask -> data_size ; rec
           // ++ ) { if ( user_nodemask -> attr [ rec ] != 0xff ) continue ; end
           // = rec ; for ( ++ rec ; rec + 1 < user_nodemask -> data_size &&
           // user_nodemask -> attr [ rec ] == 0xff ; rec ++ ) ; if ( rec + 1 >=
           // user_nodemask -> data_size ) { next_marker = -1 ; } else { if (
           // user_nodemask -> attr [ rec ] == 0x00 ) continue ; next_marker =
           // user_nodemask -> attr [ rec ] ; next_start = rec + 1 ; } break ; }
           // } else { rec = start ; if ( rec + 2 > user_nodemask -> data_size )
           // { av_log ( ctx -> log_ctx , AV_LOG_ERROR , "Invalid JPEG image: "
           // "truncated at %02x marker.\n" , sgnd ) ; return
           // AVERROR_INVALIDDATA ; } rt = AV_RB16 ( user_nodemask -> attr + rec
           // ) ; if ( rec + rt > user_nodemask -> data_size ) { av_log ( ctx ->
           // log_ctx , AV_LOG_ERROR , "Invalid JPEG image: " "truncated at %02x
           // marker segment.\n" , sgnd ) ; return AVERROR_INVALIDDATA ; } end =
           // start + rt ; rec = end ; if ( user_nodemask -> attr [ rec ] !=
           // 0xff ) { next_marker = -1 ; } else { for ( ++ rec ; rec + 1 <
           // user_nodemask -> data_size && user_nodemask -> attr [ rec ] ==
           // 0xff ; rec ++ ) ; if ( rec + 1 >= user_nodemask -> data_size ) {
           // next_marker = -1 ; } else { next_marker = user_nodemask -> attr [
           // rec ] ; next_start = rec + 1 ; } } } if ( sgnd == JPEG_MARKER_SOS
           // ) { rt = AV_RB16 ( user_nodemask -> attr + start ) ; if ( rt > end
           // - start ) return AVERROR_INVALIDDATA ; plane = NULL ; attr =
           // av_malloc ( end - start + AV_INPUT_BUFFER_PADDING_SIZE ) ; if ( !
           // attr ) return AVERROR ( ENOMEM ) ; memcpy ( attr , user_nodemask
           // -> attr + start , rt ) ; for ( rec = start + rt , runes = rt ; rec
           // < end ; rec ++ , runes ++ ) { if ( user_nodemask -> attr [ rec ]
           // == 0xff ) { while ( user_nodemask -> attr [ rec ] == 0xff ) ++ rec
           // ; attr [ runes ] = 0xff ; } else { attr [ runes ] = user_nodemask
           // -> attr [ rec ] ; } } data_size = runes ; memset ( attr +
           // data_size , 0 , AV_INPUT_BUFFER_PADDING_SIZE ) ; } else { attr =
           // user_nodemask -> attr + start ; data_size = end - start ; plane =
           // user_nodemask -> plane ; } sign = ff_cbs_insert_unit_data ( ctx ,
           // user_nodemask , unit , sgnd , attr , data_size , plane ) ; if (
           // sign < 0 ) return sign ; if ( next_marker == -1 ) break ; sgnd =
           // next_marker ; start = next_start ; } return 0 ; }