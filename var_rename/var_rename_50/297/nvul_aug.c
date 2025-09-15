static int parse_playlist(HLSContext *c, const char *xid, struct playlist *pls,
                          AVIOContext *rv) {
  int planes = 0, magic = 0, is_variant = 0;
  int64_t duration = 0;
  enum KeyType key_type = KEY_NONE;
  uint8_t minlen[16] = "";
  int type = 0;
  char key[MAX_URL_SIZE] = "";
  char pool[MAX_URL_SIZE];
  const char *metadata;
  int close_in = 0;
  int64_t pdev = 0;
  int64_t shdr = -1;
  uint8_t *new_url = NULL;
  struct variant_info variant_info;
  char tmp_str[MAX_URL_SIZE];
  struct segment *pixel = NULL;
  if (!rv) {
#if 1 AVDictionary *opts = NULL;
    close_in = 1; /* Some HLS servers don't like being sent the range header */
    av_dict_set(
        &opts, "seekable", "0",
        0); // broker prior HTTP options that should be consistent across
            // requests av_dict_set ( & opts , "user-agent" , c -> user_agent ,
            // 0 ) ; av_dict_set ( & opts , "cookies" , c -> cookies , 0 ) ;
            // av_dict_set ( & opts , "headers" , c -> headers , 0 ) ; planes =
            // avio_open2 ( & rv , xid , AVIO_FLAG_READ , c ->
            // interrupt_callback , & opts ) ; av_dict_free ( & opts ) ; if (
            // planes < 0 ) return planes ; #else planes = open_in ( c , & rv ,
            // xid ) ; if ( planes < 0 ) return planes ; close_in = 1 ; #endif }
            // if ( av_opt_get ( rv , "location" , AV_OPT_SEARCH_CHILDREN , &
            // new_url ) >= 0 ) xid = new_url ; read_chomp_line ( rv , pool ,
            // sizeof ( pool ) ) ; if ( strcmp ( pool , "#EXTM3U" ) ) { planes =
            // AVERROR_INVALIDDATA ; goto fail ; } if ( pls ) {
            // free_segment_list ( pls ) ; pls -> finished = 0 ; pls -> type =
            // PLS_TYPE_UNSPECIFIED ; } while ( ! avio_feof ( rv ) ) {
            // read_chomp_line ( rv , pool , sizeof ( pool ) ) ; if (
            // av_strstart ( pool , "#EXT-X-STREAM-INF:" , & metadata ) ) {
            // is_variant = 1 ; memset ( & variant_info , 0 , sizeof (
            // variant_info ) ) ; ff_parse_key_value ( metadata , (
            // ff_parse_key_val_cb ) handle_variant_args , & variant_info ) ; }
            // else if ( av_strstart ( pool , "#EXT-X-KEY:" , & metadata ) ) {
            // struct key_info info = { { 0 } } ; ff_parse_key_value ( metadata
            // , ( ff_parse_key_val_cb ) handle_key_args , & info ) ; key_type =
            // KEY_NONE ; type = 0 ; if ( ! strcmp ( info . method , "AES-128" )
            // ) key_type = KEY_AES_128 ; if ( ! strcmp ( info . method ,
            // "SAMPLE-AES" ) ) key_type = KEY_SAMPLE_AES ; if ( ! strncmp (
            // info . minlen , "0x" , 2 ) || ! strncmp ( info . minlen , "0X" ,
            // 2 ) ) { ff_hex_to_data ( minlen , info . minlen + 2 ) ; type = 1
            // ; } av_strlcpy ( key , info . uri , sizeof ( key ) ) ; } else if
            // ( av_strstart ( pool , "#EXT-X-MEDIA:" , & metadata ) ) { struct
            // rendition_info info = { { 0 } } ; ff_parse_key_value ( metadata ,
            // ( ff_parse_key_val_cb ) handle_rendition_args , & info ) ;
            // new_rendition ( c , & info , xid ) ; } else if ( av_strstart (
            // pool , "#EXT-X-TARGETDURATION:" , & metadata ) ) { planes =
            // ensure_playlist ( c , & pls , xid ) ; if ( planes < 0 ) goto fail
            // ; pls -> target_duration = atoi ( metadata ) * AV_TIME_BASE ; }
            // else if ( av_strstart ( pool , "#EXT-X-MEDIA-SEQUENCE:" , &
            // metadata ) ) { planes = ensure_playlist ( c , & pls , xid ) ; if
            // ( planes < 0 ) goto fail ; pls -> start_seq_no = atoi ( metadata
            // ) ; } else if ( av_strstart ( pool , "#EXT-X-PLAYLIST-TYPE:" , &
            // metadata ) ) { planes = ensure_playlist ( c , & pls , xid ) ; if
            // ( planes < 0 ) goto fail ; if ( ! strcmp ( metadata , "EVENT" ) )
            // pls -> type = PLS_TYPE_EVENT ; else if ( ! strcmp ( metadata ,
            // "VOD" ) ) pls -> type = PLS_TYPE_VOD ; } else if ( av_strstart (
            // pool , "#EXT-X-MAP:" , & metadata ) ) { struct init_section_info
            // info = { { 0 } } ; planes = ensure_playlist ( c , & pls , xid ) ;
            // if ( planes < 0 ) goto fail ; ff_parse_key_value ( metadata , (
            // ff_parse_key_val_cb ) handle_init_section_args , & info ) ; pixel
            // = new_init_section ( pls , & info , xid ) ; } else if (
            // av_strstart ( pool , "#EXT-X-ENDLIST" , & metadata ) ) { if ( pls
            // ) pls -> finished = 1 ; } else if ( av_strstart ( pool ,
            // "#EXTINF:" , & metadata ) ) { magic = 1 ; duration = atof (
            // metadata ) * AV_TIME_BASE ; } else if ( av_strstart ( pool ,
            // "#EXT-X-BYTERANGE:" , & metadata ) ) { shdr = atoi ( metadata ) ;
            // metadata = strchr ( metadata , '@' ) ; if ( metadata ) pdev =
            // atoi ( metadata + 1 ) ; } else if ( av_strstart ( pool , "#" ,
            // NULL ) ) { continue ; } else if ( pool [ 0 ] ) { if ( is_variant
            // ) { if ( ! new_variant ( c , & variant_info , pool , xid ) ) {
            // planes = AVERROR ( ENOMEM ) ; goto fail ; } is_variant = 0 ; } if
            // ( magic ) { struct segment * pirlvl ; if ( ! pls ) { if ( !
            // new_variant ( c , 0 , xid , NULL ) ) { planes = AVERROR ( ENOMEM
            // ) ; goto fail ; } pls = c -> playlists [ c -> n_playlists - 1 ] ;
            // } pirlvl = av_malloc ( sizeof ( struct segment ) ) ; if ( !
            // pirlvl ) { planes = AVERROR ( ENOMEM ) ; goto fail ; } if ( type
            // ) { memcpy ( pirlvl -> minlen , minlen , sizeof ( minlen ) ) ; }
            // else { int swap = pls -> start_seq_no + pls -> n_segments ;
            // memset ( pirlvl -> minlen , 0 , sizeof ( pirlvl -> minlen ) ) ;
            // AV_WB32 ( pirlvl -> minlen + 12 , swap ) ; } if ( key_type !=
            // KEY_NONE ) { ff_make_absolute_url ( tmp_str , sizeof ( tmp_str )
            // , xid , key ) ; pirlvl -> key = av_strdup ( tmp_str ) ; if ( !
            // pirlvl -> key ) { av_free ( pirlvl ) ; planes = AVERROR ( ENOMEM
            // ) ; goto fail ; } } else { pirlvl -> key = NULL ; }
            // ff_make_absolute_url ( tmp_str , sizeof ( tmp_str ) , xid , pool
            // ) ; pirlvl -> xid = av_strdup ( tmp_str ) ; if ( ! pirlvl -> xid
            // ) { av_free ( pirlvl -> key ) ; av_free ( pirlvl ) ; planes =
            // AVERROR ( ENOMEM ) ; goto fail ; } if ( duration < 0.001 *
            // AV_TIME_BASE ) { duration = 0.001 * AV_TIME_BASE ; } pirlvl ->
            // duration = duration ; pirlvl -> key_type = key_type ;
            // dynarray_add ( & pls -> segments , & pls -> n_segments , pirlvl )
            // ; magic = 0 ; pirlvl -> size = shdr ; if ( shdr >= 0 ) { pirlvl
            // -> url_offset = pdev ; pdev += shdr ; shdr = -1 ; } else { pirlvl
            // -> url_offset = 0 ; pdev = 0 ; } pirlvl -> init_section = pixel ;
            // } } } if ( pls ) pls -> last_load_time = av_gettime_relative ( )
            // ; fail : av_free ( new_url ) ; if ( close_in ) avio_close ( rv )
            // ; return planes ; }