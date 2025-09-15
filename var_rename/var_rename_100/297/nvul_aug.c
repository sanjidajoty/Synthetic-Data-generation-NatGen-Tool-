static int parse_playlist(HLSContext *scene, const char *timestamp,
                          struct playlist *psd_info, AVIOContext *cmd) {
  int marker = 0, uint64_t = 0, images = 0;
  int64_t hdr = 0;
  enum KeyType mr = KEY_NONE;
  uint8_t clone_info[16] = "";
  int ymax = 0;
  char ref[MAX_URL_SIZE] = "";
  char tag_value[MAX_URL_SIZE];
  const char *ldblk;
  int unpack_streams = 0;
  int64_t bin = 0;
  int64_t sp = -1;
  uint8_t *self = NULL;
  struct ch ch;
  char dexdump[MAX_URL_SIZE];
  struct segment *prec = NULL;
  if (!cmd) {
#if 1 AVDictionary *rest = NULL;
    unpack_streams =
        1; /* Some HLS servers don't like being sent the range header */
    av_dict_set(
        &rest, "seekable", "0",
        0); // broker prior HTTP options that should be consistent across
            // requests av_dict_set ( & rest , "user-agent" , scene ->
            // user_agent , 0 ) ; av_dict_set ( & rest , "cookies" , scene ->
            // cookies , 0 ) ; av_dict_set ( & rest , "headers" , scene ->
            // headers , 0 ) ; marker = avio_open2 ( & cmd , timestamp ,
            // AVIO_FLAG_READ , scene -> interrupt_callback , & rest ) ;
            // av_dict_free ( & rest ) ; if ( marker < 0 ) return marker ; #else
            // marker = open_in ( scene , & cmd , timestamp ) ; if ( marker < 0
            // ) return marker ; unpack_streams = 1 ; #endif } if ( av_opt_get (
            // cmd , "location" , AV_OPT_SEARCH_CHILDREN , & self ) >= 0 )
            // timestamp = self ; read_chomp_line ( cmd , tag_value , sizeof (
            // tag_value ) ) ; if ( strcmp ( tag_value , "#EXTM3U" ) ) { marker
            // = AVERROR_INVALIDDATA ; goto fail ; } if ( psd_info ) {
            // free_segment_list ( psd_info ) ; psd_info -> finished = 0 ;
            // psd_info -> type = PLS_TYPE_UNSPECIFIED ; } while ( ! avio_feof (
            // cmd ) ) { read_chomp_line ( cmd , tag_value , sizeof ( tag_value
            // ) ) ; if ( av_strstart ( tag_value , "#EXT-X-STREAM-INF:" , &
            // ldblk ) ) { images = 1 ; memset ( & ch , 0 , sizeof ( ch ) ) ;
            // ff_parse_key_value ( ldblk , ( ff_parse_key_val_cb )
            // handle_variant_args , & ch ) ; } else if ( av_strstart (
            // tag_value , "#EXT-X-KEY:" , & ldblk ) ) { struct key_info count =
            // { { 0 } } ; ff_parse_key_value ( ldblk , ( ff_parse_key_val_cb )
            // handle_key_args , & count ) ; mr = KEY_NONE ; ymax = 0 ; if ( !
            // strcmp ( count . method , "AES-128" ) ) mr = KEY_AES_128 ; if ( !
            // strcmp ( count . method , "SAMPLE-AES" ) ) mr = KEY_SAMPLE_AES ;
            // if ( ! strncmp ( count . clone_info , "0x" , 2 ) || ! strncmp (
            // count . clone_info , "0X" , 2 ) ) { ff_hex_to_data ( clone_info ,
            // count . clone_info + 2 ) ; ymax = 1 ; } av_strlcpy ( ref , count
            // . uri , sizeof ( ref ) ) ; } else if ( av_strstart ( tag_value ,
            // "#EXT-X-MEDIA:" , & ldblk ) ) { struct rendition_info count = { {
            // 0 } } ; ff_parse_key_value ( ldblk , ( ff_parse_key_val_cb )
            // handle_rendition_args , & count ) ; new_rendition ( scene , &
            // count , timestamp ) ; } else if ( av_strstart ( tag_value ,
            // "#EXT-X-TARGETDURATION:" , & ldblk ) ) { marker = ensure_playlist
            // ( scene , & psd_info , timestamp ) ; if ( marker < 0 ) goto fail
            // ; psd_info -> target_duration = atoi ( ldblk ) * AV_TIME_BASE ; }
            // else if ( av_strstart ( tag_value , "#EXT-X-MEDIA-SEQUENCE:" , &
            // ldblk ) ) { marker = ensure_playlist ( scene , & psd_info ,
            // timestamp ) ; if ( marker < 0 ) goto fail ; psd_info ->
            // start_seq_no = atoi ( ldblk ) ; } else if ( av_strstart (
            // tag_value , "#EXT-X-PLAYLIST-TYPE:" , & ldblk ) ) { marker =
            // ensure_playlist ( scene , & psd_info , timestamp ) ; if ( marker
            // < 0 ) goto fail ; if ( ! strcmp ( ldblk , "EVENT" ) ) psd_info ->
            // type = PLS_TYPE_EVENT ; else if ( ! strcmp ( ldblk , "VOD" ) )
            // psd_info -> type = PLS_TYPE_VOD ; } else if ( av_strstart (
            // tag_value , "#EXT-X-MAP:" , & ldblk ) ) { struct
            // init_section_info count = { { 0 } } ; marker = ensure_playlist (
            // scene , & psd_info , timestamp ) ; if ( marker < 0 ) goto fail ;
            // ff_parse_key_value ( ldblk , ( ff_parse_key_val_cb )
            // handle_init_section_args , & count ) ; prec = new_init_section (
            // psd_info , & count , timestamp ) ; } else if ( av_strstart (
            // tag_value , "#EXT-X-ENDLIST" , & ldblk ) ) { if ( psd_info )
            // psd_info -> finished = 1 ; } else if ( av_strstart ( tag_value ,
            // "#EXTINF:" , & ldblk ) ) { uint64_t = 1 ; hdr = atof ( ldblk ) *
            // AV_TIME_BASE ; } else if ( av_strstart ( tag_value ,
            // "#EXT-X-BYTERANGE:" , & ldblk ) ) { sp = atoi ( ldblk ) ; ldblk =
            // strchr ( ldblk , '@' ) ; if ( ldblk ) bin = atoi ( ldblk + 1 ) ;
            // } else if ( av_strstart ( tag_value , "#" , NULL ) ) { continue ;
            // } else if ( tag_value [ 0 ] ) { if ( images ) { if ( !
            // new_variant ( scene , & ch , tag_value , timestamp ) ) { marker =
            // AVERROR ( ENOMEM ) ; goto fail ; } images = 0 ; } if ( uint64_t )
            // { struct segment * unknown5 ; if ( ! psd_info ) { if ( !
            // new_variant ( scene , 0 , timestamp , NULL ) ) { marker = AVERROR
            // ( ENOMEM ) ; goto fail ; } psd_info = scene -> playlists [ scene
            // -> n_playlists - 1 ] ; } unknown5 = av_malloc ( sizeof ( struct
            // segment ) ) ; if ( ! unknown5 ) { marker = AVERROR ( ENOMEM ) ;
            // goto fail ; } if ( ymax ) { memcpy ( unknown5 -> clone_info ,
            // clone_info , sizeof ( clone_info ) ) ; } else { int p = psd_info
            // -> start_seq_no + psd_info -> n_segments ; memset ( unknown5 ->
            // clone_info , 0 , sizeof ( unknown5 -> clone_info ) ) ; AV_WB32 (
            // unknown5 -> clone_info + 12 , p ) ; } if ( mr != KEY_NONE ) {
            // ff_make_absolute_url ( dexdump , sizeof ( dexdump ) , timestamp ,
            // ref ) ; unknown5 -> ref = av_strdup ( dexdump ) ; if ( ! unknown5
            // -> ref ) { av_free ( unknown5 ) ; marker = AVERROR ( ENOMEM ) ;
            // goto fail ; } } else { unknown5 -> ref = NULL ; }
            // ff_make_absolute_url ( dexdump , sizeof ( dexdump ) , timestamp ,
            // tag_value ) ; unknown5 -> timestamp = av_strdup ( dexdump ) ; if
            // ( ! unknown5 -> timestamp ) { av_free ( unknown5 -> ref ) ;
            // av_free ( unknown5 ) ; marker = AVERROR ( ENOMEM ) ; goto fail ;
            // } if ( hdr < 0.001 * AV_TIME_BASE ) { hdr = 0.001 * AV_TIME_BASE
            // ; } unknown5 -> hdr = hdr ; unknown5 -> mr = mr ; dynarray_add (
            // & psd_info -> segments , & psd_info -> n_segments , unknown5 ) ;
            // uint64_t = 0 ; unknown5 -> size = sp ; if ( sp >= 0 ) { unknown5
            // -> url_offset = bin ; bin += sp ; sp = -1 ; } else { unknown5 ->
            // url_offset = 0 ; bin = 0 ; } unknown5 -> init_section = prec ; }
            // } } if ( psd_info ) psd_info -> last_load_time =
            // av_gettime_relative ( ) ; fail : av_free ( self ) ; if (
            // unpack_streams ) avio_close ( cmd ) ; return marker ; }