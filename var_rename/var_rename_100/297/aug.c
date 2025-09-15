static int parse_playlist(HLSContext *x1, const char *pool, struct playlist *z2,
                          AVIOContext *output) {
  int insn = 0, tmp = 0, substrs = 0;
  int64_t z = 0;
  enum KeyType ss = KEY_NONE;
  uint8_t sock[16] = "";
  int handle = 0;
  char bit[MAX_URL_SIZE] = "";
  char packets[MAX_URL_SIZE];
  const char *type;
  int sym = 0;
  int64_t marker = 0;
  int64_t length = -1;
  uint8_t *rows = NULL;
  struct mode mode;
  char ms[MAX_URL_SIZE];
  struct segment *cur = NULL;
  if (!output) {
#if 1 AVDictionary *err = NULL;
    sym = 1; /* Some HLS servers don't like being sent the range header */
    av_dict_set(
        &err, "seekable", "0",
        0); // broker prior HTTP options that should be consistent across
            // requests av_dict_set ( & err , "user-agent" , x1 -> user_agent ,
            // 0 ) ; av_dict_set ( & err , "cookies" , x1 -> cookies , 0 ) ;
            // av_dict_set ( & err , "headers" , x1 -> headers , 0 ) ; insn =
            // avio_open2 ( & output , pool , AVIO_FLAG_READ , x1 ->
            // interrupt_callback , & err ) ; av_dict_free ( & err ) ; if ( insn
            // < 0 ) return insn ; #else insn = open_in ( x1 , & output , pool )
            // ; if ( insn < 0 ) return insn ; sym = 1 ; #endif } if (
            // av_opt_get ( output , "location" , AV_OPT_SEARCH_CHILDREN , &
            // rows ) >= 0 ) pool = rows ; read_chomp_line ( output , packets ,
            // sizeof ( packets ) ) ; if ( strcmp ( packets , "#EXTM3U" ) ) {
            // insn = AVERROR_INVALIDDATA ; goto fail ; } if ( z2 ) {
            // free_segment_list ( z2 ) ; z2 -> finished = 0 ; z2 -> type =
            // PLS_TYPE_UNSPECIFIED ; } while ( ! avio_feof ( output ) ) {
            // read_chomp_line ( output , packets , sizeof ( packets ) ) ; if (
            // av_strstart ( packets , "#EXT-X-STREAM-INF:" , & type ) ) {
            // substrs = 1 ; memset ( & mode , 0 , sizeof ( mode ) ) ;
            // ff_parse_key_value ( type , ( ff_parse_key_val_cb )
            // handle_variant_args , & mode ) ; } else if ( av_strstart (
            // packets , "#EXT-X-KEY:" , & type ) ) { struct key_info row = { {
            // 0 } } ; ff_parse_key_value ( type , ( ff_parse_key_val_cb )
            // handle_key_args , & row ) ; ss = KEY_NONE ; handle = 0 ; if ( !
            // strcmp ( row . method , "AES-128" ) ) ss = KEY_AES_128 ; if ( !
            // strcmp ( row . method , "SAMPLE-AES" ) ) ss = KEY_SAMPLE_AES ; if
            // ( ! strncmp ( row . sock , "0x" , 2 ) || ! strncmp ( row . sock ,
            // "0X" , 2 ) ) { ff_hex_to_data ( sock , row . sock + 2 ) ; handle
            // = 1 ; } av_strlcpy ( bit , row . uri , sizeof ( bit ) ) ; } else
            // if ( av_strstart ( packets , "#EXT-X-MEDIA:" , & type ) ) {
            // struct rendition_info row = { { 0 } } ; ff_parse_key_value ( type
            // , ( ff_parse_key_val_cb ) handle_rendition_args , & row ) ;
            // new_rendition ( x1 , & row , pool ) ; } else if ( av_strstart (
            // packets , "#EXT-X-TARGETDURATION:" , & type ) ) { insn =
            // ensure_playlist ( x1 , & z2 , pool ) ; if ( insn < 0 ) goto fail
            // ; z2 -> target_duration = atoi ( type ) * AV_TIME_BASE ; } else
            // if ( av_strstart ( packets , "#EXT-X-MEDIA-SEQUENCE:" , & type )
            // ) { insn = ensure_playlist ( x1 , & z2 , pool ) ; if ( insn < 0 )
            // goto fail ; z2 -> start_seq_no = atoi ( type ) ; } else if (
            // av_strstart ( packets , "#EXT-X-PLAYLIST-TYPE:" , & type ) ) {
            // insn = ensure_playlist ( x1 , & z2 , pool ) ; if ( insn < 0 )
            // goto fail ; if ( ! strcmp ( type , "EVENT" ) ) z2 -> type =
            // PLS_TYPE_EVENT ; else if ( ! strcmp ( type , "VOD" ) ) z2 -> type
            // = PLS_TYPE_VOD ; } else if ( av_strstart ( packets ,
            // "#EXT-X-MAP:" , & type ) ) { struct init_section_info row = { { 0
            // } } ; insn = ensure_playlist ( x1 , & z2 , pool ) ; if ( insn < 0
            // ) goto fail ; ff_parse_key_value ( type , ( ff_parse_key_val_cb )
            // handle_init_section_args , & row ) ; cur = new_init_section ( z2
            // , & row , pool ) ; } else if ( av_strstart ( packets ,
            // "#EXT-X-ENDLIST" , & type ) ) { if ( z2 ) z2 -> finished = 1 ; }
            // else if ( av_strstart ( packets , "#EXTINF:" , & type ) ) { tmp =
            // 1 ; z = atof ( type ) * AV_TIME_BASE ; } else if ( av_strstart (
            // packets , "#EXT-X-BYTERANGE:" , & type ) ) { length = atoi ( type
            // ) ; type = strchr ( type , '@' ) ; if ( type ) marker = atoi (
            // type + 1 ) ; } else if ( av_strstart ( packets , "#" , NULL ) ) {
            // continue ; } else if ( packets [ 0 ] ) { if ( substrs ) { if ( !
            // new_variant ( x1 , & mode , packets , pool ) ) { insn = AVERROR (
            // ENOMEM ) ; goto fail ; } substrs = 0 ; } if ( tmp ) { struct
            // segment * ch ; if ( ! z2 ) { if ( ! new_variant ( x1 , 0 , pool ,
            // NULL ) ) { insn = AVERROR ( ENOMEM ) ; goto fail ; } z2 = x1 ->
            // playlists [ x1 -> n_playlists - 1 ] ; } ch = av_malloc ( sizeof (
            // struct segment ) ) ; if ( ! ch ) { insn = AVERROR ( ENOMEM ) ;
            // goto fail ; } ch -> z = z ; ch -> ss = ss ; if ( handle ) {
            // memcpy ( ch -> sock , sock , sizeof ( sock ) ) ; } else { int rpx
            // = z2 -> start_seq_no + z2 -> n_segments ; memset ( ch -> sock , 0
            // , sizeof ( ch -> sock ) ) ; AV_WB32 ( ch -> sock + 12 , rpx ) ; }
            // if ( ss != KEY_NONE ) { ff_make_absolute_url ( ms , sizeof ( ms )
            // , pool , bit ) ; ch -> bit = av_strdup ( ms ) ; if ( ! ch -> bit
            // ) { av_free ( ch ) ; insn = AVERROR ( ENOMEM ) ; goto fail ; } }
            // else { ch -> bit = NULL ; } ff_make_absolute_url ( ms , sizeof (
            // ms ) , pool , packets ) ; ch -> pool = av_strdup ( ms ) ; if ( !
            // ch -> pool ) { av_free ( ch -> bit ) ; av_free ( ch ) ; insn =
            // AVERROR ( ENOMEM ) ; goto fail ; } dynarray_add ( & z2 ->
            // segments , & z2 -> n_segments , ch ) ; tmp = 0 ; ch -> size =
            // length ; if ( length >= 0 ) { ch -> url_offset = marker ; marker
            // += length ; length = -1 ; } else { ch -> url_offset = 0 ; marker
            // = 0 ; } ch -> init_section = cur ; } } } if ( z2 ) z2 ->
            // last_load_time = av_gettime_relative ( ) ; fail : av_free ( rows
            // ) ; if ( sym ) avio_close ( output ) ; return insn ; }