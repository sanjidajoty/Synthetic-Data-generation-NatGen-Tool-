static int cbs_jpeg_split_fragment(CodedBitstreamContext *mr,
                                   CodedBitstreamFragment *offsets, int mask) {
  AVBufferRef *data_ref;
  uint8_t *iov_base;
  size_t data_size;
  int unit, passwd, list, marker, next_start, next_marker;
  int temp, ms, j, length;
  if (offsets->data_size <
      4) { // Definitely too short to be meaningful. return AVERROR_INVALIDDATA
           // ; } for ( ms = 0 ; ms + 1 < offsets -> data_size && offsets ->
           // iov_base [ ms ] != 0xff ; ms ++ ) ; if ( ms > 0 ) { av_log ( mr ->
           // log_ctx , AV_LOG_WARNING , "Discarding %d bytes at " "beginning of
           // image.\n" , ms ) ; } for ( ++ ms ; ms + 1 < offsets -> data_size
           // && offsets -> iov_base [ ms ] == 0xff ; ms ++ ) ; if ( ms + 1 >=
           // offsets -> data_size && offsets -> iov_base [ ms ] ) { av_log ( mr
           // -> log_ctx , AV_LOG_ERROR , "Invalid JPEG image: " "no SOI marker
           // found.\n" ) ; return AVERROR_INVALIDDATA ; } marker = offsets ->
           // iov_base [ ms ] ; if ( marker != JPEG_MARKER_SOI ) { av_log ( mr
           // -> log_ctx , AV_LOG_ERROR , "Invalid JPEG image: first " "marker
           // is %02x, should be SOI.\n" , marker ) ; return AVERROR_INVALIDDATA
           // ; } for ( ++ ms ; ms + 1 < offsets -> data_size && offsets ->
           // iov_base [ ms ] == 0xff ; ms ++ ) ; if ( ms + 1 >= offsets ->
           // data_size ) { av_log ( mr -> log_ctx , AV_LOG_ERROR , "Invalid
           // JPEG image: " "no image content found.\n" ) ; return
           // AVERROR_INVALIDDATA ; } marker = offsets -> iov_base [ ms ] ;
           // passwd = ms + 1 ; for ( unit = 0 ; ; unit ++ ) { if ( marker ==
           // JPEG_MARKER_EOI ) { break ; } else if ( marker == JPEG_MARKER_SOS
           // ) { for ( ms = passwd ; ms + 1 < offsets -> data_size ; ms ++ ) {
           // if ( offsets -> iov_base [ ms ] != 0xff ) continue ; list = ms ;
           // for ( ++ ms ; ms + 1 < offsets -> data_size && offsets -> iov_base
           // [ ms ] == 0xff ; ms ++ ) ; if ( ms + 1 >= offsets -> data_size ) {
           // next_marker = -1 ; } else { if ( offsets -> iov_base [ ms ] ==
           // 0x00 ) continue ; next_marker = offsets -> iov_base [ ms ] ;
           // next_start = ms + 1 ; } break ; } } else { ms = passwd ; if ( ms +
           // 2 > offsets -> data_size ) { av_log ( mr -> log_ctx , AV_LOG_ERROR
           // , "Invalid JPEG image: " "truncated at %02x marker.\n" , marker )
           // ; return AVERROR_INVALIDDATA ; } length = AV_RB16 ( offsets ->
           // iov_base + ms ) ; if ( ms + length > offsets -> data_size ) {
           // av_log ( mr -> log_ctx , AV_LOG_ERROR , "Invalid JPEG image: "
           // "truncated at %02x marker segment.\n" , marker ) ; return
           // AVERROR_INVALIDDATA ; } list = passwd + length ; ms = list ; if (
           // offsets -> iov_base [ ms ] != 0xff ) { next_marker = -1 ; } else {
           // for ( ++ ms ; ms + 1 < offsets -> data_size && offsets -> iov_base
           // [ ms ] == 0xff ; ms ++ ) ; if ( ms + 1 >= offsets -> data_size ) {
           // next_marker = -1 ; } else { next_marker = offsets -> iov_base [ ms
           // ] ; next_start = ms + 1 ; } } } if ( marker == JPEG_MARKER_SOS ) {
           // length = AV_RB16 ( offsets -> iov_base + passwd ) ; data_ref =
           // NULL ; iov_base = av_malloc ( list - passwd +
           // AV_INPUT_BUFFER_PADDING_SIZE ) ; if ( ! iov_base ) return AVERROR
           // ( ENOMEM ) ; memcpy ( iov_base , offsets -> iov_base + passwd ,
           // length ) ; for ( ms = passwd + length , j = length ; ms < list ;
           // ms ++ , j ++ ) { if ( offsets -> iov_base [ ms ] == 0xff ) { while
           // ( offsets -> iov_base [ ms ] == 0xff ) ++ ms ; iov_base [ j ] =
           // 0xff ; } else { iov_base [ j ] = offsets -> iov_base [ ms ] ; } }
           // data_size = j ; memset ( iov_base + data_size , 0 ,
           // AV_INPUT_BUFFER_PADDING_SIZE ) ; } else { iov_base = offsets ->
           // iov_base + passwd ; data_size = list - passwd ; data_ref = offsets
           // -> data_ref ; } temp = ff_cbs_insert_unit_data ( mr , offsets ,
           // unit , marker , iov_base , data_size , data_ref ) ; if ( temp < 0
           // ) return temp ; if ( next_marker == -1 ) break ; marker =
           // next_marker ; passwd = next_start ; } return 0 ; }