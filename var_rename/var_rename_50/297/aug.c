static int parse_playlist(HLSContext *user_nodemask, const char *unpack_streams,
                          struct playlist *pls, AVIOContext *in) {
  int ret = 0, is_segment = 0, scale = 0;
  int64_t duration = 0;
  enum KeyType length = KEY_NONE;
  uint8_t iv[16] = "";
  int has_iv = 0;
  char prcvind[MAX_URL_SIZE] = "";
  char line[MAX_URL_SIZE];
  const char *node;
  int close_in = 0;
  int64_t sections = 0;
  int64_t fmt = -1;
  uint8_t *dev = NULL;
  struct green green;
  char methods[MAX_URL_SIZE];
  struct segment *position = NULL;
  if (!in) {
#if 1 AVDictionary *opts = NULL;
    close_in = 1; /* Some HLS servers don't like being sent the range header */
    av_dict_set(
        &opts, "seekable", "0",
        0); // broker prior HTTP options that should be consistent across
            // requests av_dict_set ( & opts , "user-agent" , user_nodemask ->
            // user_agent , 0 ) ; av_dict_set ( & opts , "cookies" ,
            // user_nodemask -> cookies , 0 ) ; av_dict_set ( & opts , "headers"
            // , user_nodemask -> headers , 0 ) ; ret = avio_open2 ( & in ,
            // unpack_streams , AVIO_FLAG_READ , user_nodemask ->
            // interrupt_callback , & opts ) ; av_dict_free ( & opts ) ; if (
            // ret < 0 ) return ret ; #else ret = open_in ( user_nodemask , & in
            // , unpack_streams ) ; if ( ret < 0 ) return ret ; close_in = 1 ;
            // #endif } if ( av_opt_get ( in , "location" ,
            // AV_OPT_SEARCH_CHILDREN , & dev ) >= 0 ) unpack_streams = dev ;
            // read_chomp_line ( in , line , sizeof ( line ) ) ; if ( strcmp (
            // line , "#EXTM3U" ) ) { ret = AVERROR_INVALIDDATA ; goto fail ; }
            // if ( pls ) { free_segment_list ( pls ) ; pls -> finished = 0 ;
            // pls -> type = PLS_TYPE_UNSPECIFIED ; } while ( ! avio_feof ( in )
            // ) { read_chomp_line ( in , line , sizeof ( line ) ) ; if (
            // av_strstart ( line , "#EXT-X-STREAM-INF:" , & node ) ) { scale =
            // 1 ; memset ( & green , 0 , sizeof ( green ) ) ;
            // ff_parse_key_value ( node , ( ff_parse_key_val_cb )
            // handle_variant_args , & green ) ; } else if ( av_strstart ( line
            // , "#EXT-X-KEY:" , & node ) ) { struct key_info info = { { 0 } } ;
            // ff_parse_key_value ( node , ( ff_parse_key_val_cb )
            // handle_key_args , & info ) ; length = KEY_NONE ; has_iv = 0 ; if
            // ( ! strcmp ( info . method , "AES-128" ) ) length = KEY_AES_128 ;
            // if ( ! strcmp ( info . method , "SAMPLE-AES" ) ) length =
            // KEY_SAMPLE_AES ; if ( ! strncmp ( info . iv , "0x" , 2 ) || !
            // strncmp ( info . iv , "0X" , 2 ) ) { ff_hex_to_data ( iv , info .
            // iv + 2 ) ; has_iv = 1 ; } av_strlcpy ( prcvind , info . uri ,
            // sizeof ( prcvind ) ) ; } else if ( av_strstart ( line ,
            // "#EXT-X-MEDIA:" , & node ) ) { struct rendition_info info = { { 0
            // } } ; ff_parse_key_value ( node , ( ff_parse_key_val_cb )
            // handle_rendition_args , & info ) ; new_rendition ( user_nodemask
            // , & info , unpack_streams ) ; } else if ( av_strstart ( line ,
            // "#EXT-X-TARGETDURATION:" , & node ) ) { ret = ensure_playlist (
            // user_nodemask , & pls , unpack_streams ) ; if ( ret < 0 ) goto
            // fail ; pls -> target_duration = atoi ( node ) * AV_TIME_BASE ; }
            // else if ( av_strstart ( line , "#EXT-X-MEDIA-SEQUENCE:" , & node
            // ) ) { ret = ensure_playlist ( user_nodemask , & pls ,
            // unpack_streams ) ; if ( ret < 0 ) goto fail ; pls -> start_seq_no
            // = atoi ( node ) ; } else if ( av_strstart ( line ,
            // "#EXT-X-PLAYLIST-TYPE:" , & node ) ) { ret = ensure_playlist (
            // user_nodemask , & pls , unpack_streams ) ; if ( ret < 0 ) goto
            // fail ; if ( ! strcmp ( node , "EVENT" ) ) pls -> type =
            // PLS_TYPE_EVENT ; else if ( ! strcmp ( node , "VOD" ) ) pls ->
            // type = PLS_TYPE_VOD ; } else if ( av_strstart ( line ,
            // "#EXT-X-MAP:" , & node ) ) { struct init_section_info info = { {
            // 0 } } ; ret = ensure_playlist ( user_nodemask , & pls ,
            // unpack_streams ) ; if ( ret < 0 ) goto fail ; ff_parse_key_value
            // ( node , ( ff_parse_key_val_cb ) handle_init_section_args , &
            // info ) ; position = new_init_section ( pls , & info ,
            // unpack_streams ) ; } else if ( av_strstart ( line ,
            // "#EXT-X-ENDLIST" , & node ) ) { if ( pls ) pls -> finished = 1 ;
            // } else if ( av_strstart ( line , "#EXTINF:" , & node ) ) {
            // is_segment = 1 ; duration = atof ( node ) * AV_TIME_BASE ; } else
            // if ( av_strstart ( line , "#EXT-X-BYTERANGE:" , & node ) ) { fmt
            // = atoi ( node ) ; node = strchr ( node , '@' ) ; if ( node )
            // sections = atoi ( node + 1 ) ; } else if ( av_strstart ( line ,
            // "#" , NULL ) ) { continue ; } else if ( line [ 0 ] ) { if ( scale
            // ) { if ( ! new_variant ( user_nodemask , & green , line ,
            // unpack_streams ) ) { ret = AVERROR ( ENOMEM ) ; goto fail ; }
            // scale = 0 ; } if ( is_segment ) { struct segment * seg ; if ( !
            // pls ) { if ( ! new_variant ( user_nodemask , 0 , unpack_streams ,
            // NULL ) ) { ret = AVERROR ( ENOMEM ) ; goto fail ; } pls =
            // user_nodemask -> playlists [ user_nodemask -> n_playlists - 1 ] ;
            // } seg = av_malloc ( sizeof ( struct segment ) ) ; if ( ! seg ) {
            // ret = AVERROR ( ENOMEM ) ; goto fail ; } seg -> duration =
            // duration ; seg -> length = length ; if ( has_iv ) { memcpy ( seg
            // -> iv , iv , sizeof ( iv ) ) ; } else { int anal = pls ->
            // start_seq_no + pls -> n_segments ; memset ( seg -> iv , 0 ,
            // sizeof ( seg -> iv ) ) ; AV_WB32 ( seg -> iv + 12 , anal ) ; } if
            // ( length != KEY_NONE ) { ff_make_absolute_url ( methods , sizeof
            // ( methods ) , unpack_streams , prcvind ) ; seg -> prcvind =
            // av_strdup ( methods ) ; if ( ! seg -> prcvind ) { av_free ( seg )
            // ; ret = AVERROR ( ENOMEM ) ; goto fail ; } } else { seg ->
            // prcvind = NULL ; } ff_make_absolute_url ( methods , sizeof (
            // methods ) , unpack_streams , line ) ; seg -> unpack_streams =
            // av_strdup ( methods ) ; if ( ! seg -> unpack_streams ) { av_free
            // ( seg -> prcvind ) ; av_free ( seg ) ; ret = AVERROR ( ENOMEM ) ;
            // goto fail ; } dynarray_add ( & pls -> segments , & pls ->
            // n_segments , seg ) ; is_segment = 0 ; seg -> size = fmt ; if (
            // fmt >= 0 ) { seg -> url_offset = sections ; sections += fmt ; fmt
            // = -1 ; } else { seg -> url_offset = 0 ; sections = 0 ; } seg ->
            // init_section = position ; } } } if ( pls ) pls -> last_load_time
            // = av_gettime_relative ( ) ; fail : av_free ( dev ) ; if (
            // close_in ) avio_close ( in ) ; return ret ; }