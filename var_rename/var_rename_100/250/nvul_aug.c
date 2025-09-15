static int track_header(VividasDemuxContext *next_in, AVFormatContext *nc,
                        uint8_t *scan, int sock) {
  int address, input, field;
  int64_t depth;
  int entries;
  int proto;
  AVIOContext v, *base = &v;
  ffio_init_context(base, scan, sock, 0, NULL, NULL, NULL, NULL);
  ffio_read_varlen(
      base); // track_header_len avio_r8 ( base ) ; // '1' entries =
             // ffio_read_varlen ( base ) ; for ( address = 0 ; address <
             // entries ; address ++ ) { int length = avio_r8 ( base ) ; if (
             // avio_feof ( base ) ) return AVERROR_EOF ; for ( input = 0 ;
             // input < length ; input ++ ) { if ( avio_feof ( base ) ) return
             // AVERROR_EOF ; avio_r8 ( base ) ; // val_3 avio_r8 ( base ) ; //
             // val_4 } } avio_r8 ( base ) ; // num_streams depth = avio_tell (
             // base ) ; depth += ffio_read_varlen ( base ) ; // val_5 avio_r8 (
             // base ) ; // '2' proto = avio_r8 ( base ) ; avio_seek ( base ,
             // depth , SEEK_SET ) ; if ( proto != 1 ) { av_log ( nc ,
             // AV_LOG_ERROR , "number of video tracks %d is not 1\n" , proto )
             // ; return AVERROR_PATCHWELCOME ; } for ( address = 0 ; address <
             // proto ; address ++ ) { AVStream * parent = avformat_new_stream (
             // nc , NULL ) ; int plane , progress ; if ( ! parent ) return
             // AVERROR ( ENOMEM ) ; parent -> id = address ; parent -> codecpar
             // -> codec_type = AVMEDIA_TYPE_VIDEO ; parent -> codecpar ->
             // codec_id = AV_CODEC_ID_VP6 ; depth = avio_tell ( base ) ; depth
             // += ffio_read_varlen ( base ) ; avio_r8 ( base ) ; // '3' avio_r8
             // ( base ) ; // val_7 plane = avio_rl32 ( base ) ; // frame_time
             // progress = avio_rl32 ( base ) ; // time_base avpriv_set_pts_info
             // ( parent , 64 , plane , progress ) ; parent -> nb_frames =
             // avio_rl32 ( base ) ; // n frames parent -> codecpar -> width =
             // avio_rl16 ( base ) ; // width parent -> codecpar -> height =
             // avio_rl16 ( base ) ; // height avio_r8 ( base ) ; // val_8
             // avio_rl32 ( base ) ; // val_9 avio_seek ( base , depth ,
             // SEEK_SET ) ; } depth = avio_tell ( base ) ; depth +=
             // ffio_read_varlen ( base ) ; // val_10 avio_r8 ( base ) ; // '4'
             // next_in -> num_audio = avio_r8 ( base ) ; avio_seek ( base ,
             // depth , SEEK_SET ) ; if ( next_in -> num_audio != 1 ) av_log (
             // nc , AV_LOG_WARNING , "number of audio tracks %d is not 1\n" ,
             // next_in -> num_audio ) ; for ( address = 0 ; address < next_in
             // -> num_audio ; address ++ ) { int tmp2 ; AVStream * parent =
             // avformat_new_stream ( nc , NULL ) ; if ( ! parent ) return
             // AVERROR ( ENOMEM ) ; parent -> id = proto + address ; parent ->
             // codecpar -> codec_type = AVMEDIA_TYPE_AUDIO ; parent -> codecpar
             // -> codec_id = AV_CODEC_ID_VORBIS ; depth = avio_tell ( base ) ;
             // depth += ffio_read_varlen ( base ) ; // length avio_r8 ( base )
             // ; // '5' avio_r8 ( base ) ; //codec_id avio_rl16 ( base ) ;
             // //codec_subid parent -> codecpar -> channels = avio_rl16 ( base
             // ) ; // channels parent -> codecpar -> sample_rate = avio_rl32 (
             // base ) ; // sample_rate avio_seek ( base , 10 , SEEK_CUR ) ; //
             // data_1 tmp2 = avio_r8 ( base ) ; avio_seek ( base , tmp2 ,
             // SEEK_CUR ) ; // data_2 avio_r8 ( base ) ; // zeropad if (
             // avio_tell ( base ) < depth ) { int si ; int tlen = 1 ; int
             // compno [ 256 ] ; int sp = 1 ; uint8_t * list ; ffio_read_varlen
             // ( base ) ; // val_13 avio_r8 ( base ) ; // '19' ffio_read_varlen
             // ( base ) ; // len_3 si = avio_r8 ( base ) ; for ( input = 0 ;
             // input < si ; input ++ ) { uint64_t path = ffio_read_varlen (
             // base ) ; if ( path > INT_MAX / 2 - tlen ) { return
             // AVERROR_INVALIDDATA ; } compno [ input ] = path ; tlen += path +
             // 1 + path / 255 ; } field = ff_alloc_extradata ( parent ->
             // codecpar , tlen ) ; if ( field < 0 ) return field ; list =
             // parent -> codecpar -> extradata ; list [ 0 ] = 2 ; for ( input =
             // 0 ; input < si - 1 ; input ++ ) { unsigned std = av_xiphlacing (
             // & list [ sp ] , compno [ input ] ) ; av_assert0 ( std <= tlen -
             // sp ) ; sp += std ; } for ( input = 0 ; input < si ; input ++ ) {
             // int field = avio_read ( base , & list [ sp ] , compno [ input ]
             // ) ; if ( field < compno [ input ] ) { parent -> codecpar ->
             // extradata_size = 0 ; av_freep ( & parent -> codecpar ->
             // extradata ) ; break ; } av_assert0 ( compno [ input ] <= tlen -
             // sp ) ; sp += compno [ input ] ; } if ( sp < parent -> codecpar
             // -> extradata_size ) parent -> codecpar -> extradata_size = sp ;
             // } } return 0 ; }