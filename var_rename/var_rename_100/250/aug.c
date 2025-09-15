static int track_header(VividasDemuxContext *page, AVFormatContext *sin_port,
                        uint8_t *profile, int packet_size) {
  int next_in, sdb_parent, rc;
  int64_t zfree;
  int rotated_image;
  int dummy;
  AVIOContext pos, *pchg = &pos;
  ffio_init_context(pchg, profile, packet_size, 0, NULL, NULL, NULL, NULL);
  ffio_read_varlen(
      pchg); // track_header_len avio_r8 ( pchg ) ; // '1' rotated_image =
             // ffio_read_varlen ( pchg ) ; for ( next_in = 0 ; next_in <
             // rotated_image ; next_in ++ ) { int filename = avio_r8 ( pchg ) ;
             // if ( avio_feof ( pchg ) ) return AVERROR_EOF ; for ( sdb_parent
             // = 0 ; sdb_parent < filename ; sdb_parent ++ ) { if ( avio_feof (
             // pchg ) ) return AVERROR_EOF ; avio_r8 ( pchg ) ; // val_3
             // avio_r8 ( pchg ) ; // val_4 } } avio_r8 ( pchg ) ; //
             // num_streams zfree = avio_tell ( pchg ) ; zfree +=
             // ffio_read_varlen ( pchg ) ; // val_5 avio_r8 ( pchg ) ; // '2'
             // dummy = avio_r8 ( pchg ) ; avio_seek ( pchg , zfree , SEEK_SET )
             // ; if ( dummy != 1 ) { av_log ( sin_port , AV_LOG_ERROR , "number
             // of video tracks %d is not 1\n" , dummy ) ; return
             // AVERROR_PATCHWELCOME ; } for ( next_in = 0 ; next_in < dummy ;
             // next_in ++ ) { AVStream * mod = avformat_new_stream ( sin_port ,
             // NULL ) ; int compno , pixel_value ; if ( ! mod ) return AVERROR
             // ( ENOMEM ) ; mod -> id = next_in ; mod -> codecpar -> codec_type
             // = AVMEDIA_TYPE_VIDEO ; mod -> codecpar -> codec_id =
             // AV_CODEC_ID_VP6 ; zfree = avio_tell ( pchg ) ; zfree +=
             // ffio_read_varlen ( pchg ) ; avio_r8 ( pchg ) ; // '3' avio_r8 (
             // pchg ) ; // val_7 compno = avio_rl32 ( pchg ) ; // frame_time
             // pixel_value = avio_rl32 ( pchg ) ; // time_base
             // avpriv_set_pts_info ( mod , 64 , compno , pixel_value ) ; mod ->
             // nb_frames = avio_rl32 ( pchg ) ; // n frames mod -> codecpar ->
             // width = avio_rl16 ( pchg ) ; // width mod -> codecpar -> height
             // = avio_rl16 ( pchg ) ; // height avio_r8 ( pchg ) ; // val_8
             // avio_rl32 ( pchg ) ; // val_9 avio_seek ( pchg , zfree ,
             // SEEK_SET ) ; } zfree = avio_tell ( pchg ) ; zfree +=
             // ffio_read_varlen ( pchg ) ; // val_10 avio_r8 ( pchg ) ; // '4'
             // page -> num_audio = avio_r8 ( pchg ) ; avio_seek ( pchg , zfree
             // , SEEK_SET ) ; if ( page -> num_audio != 1 ) av_log ( sin_port ,
             // AV_LOG_WARNING , "number of audio tracks %d is not 1\n" , page
             // -> num_audio ) ; for ( next_in = 0 ; next_in < page -> num_audio
             // ; next_in ++ ) { int id ; AVStream * mod = avformat_new_stream (
             // sin_port , NULL ) ; if ( ! mod ) return AVERROR ( ENOMEM ) ; mod
             // -> id = dummy + next_in ; mod -> codecpar -> codec_type =
             // AVMEDIA_TYPE_AUDIO ; mod -> codecpar -> codec_id =
             // AV_CODEC_ID_VORBIS ; zfree = avio_tell ( pchg ) ; zfree +=
             // ffio_read_varlen ( pchg ) ; // length avio_r8 ( pchg ) ; // '5'
             // avio_r8 ( pchg ) ; //codec_id avio_rl16 ( pchg ) ; //codec_subid
             // mod -> codecpar -> channels = avio_rl16 ( pchg ) ; // channels
             // mod -> codecpar -> sample_rate = avio_rl32 ( pchg ) ; //
             // sample_rate avio_seek ( pchg , 10 , SEEK_CUR ) ; // data_1 id =
             // avio_r8 ( pchg ) ; avio_seek ( pchg , id , SEEK_CUR ) ; //
             // data_2 avio_r8 ( pchg ) ; // zeropad if ( avio_tell ( pchg ) <
             // zfree ) { int name_len ; int args = 0 ; int prcvind [ 256 ] ;
             // int r = 1 ; uint8_t * buf_len ; ffio_read_varlen ( pchg ) ; //
             // val_13 avio_r8 ( pchg ) ; // '19' ffio_read_varlen ( pchg ) ; //
             // len_3 name_len = avio_r8 ( pchg ) ; for ( sdb_parent = 0 ;
             // sdb_parent < name_len ; sdb_parent ++ ) { uint64_t property =
             // ffio_read_varlen ( pchg ) ; if ( property > INT_MAX / 2 - args )
             // { return AVERROR_INVALIDDATA ; } prcvind [ sdb_parent ] =
             // property ; args += property ; } rc = ff_alloc_extradata ( mod ->
             // codecpar , 64 + args + args / 255 ) ; if ( rc < 0 ) return rc ;
             // buf_len = mod -> codecpar -> extradata ; buf_len [ 0 ] = 2 ; for
             // ( sdb_parent = 0 ; sdb_parent < name_len - 1 ; sdb_parent ++ ) {
             // unsigned next = av_xiphlacing ( & buf_len [ r ] , prcvind [
             // sdb_parent ] ) ; if ( next > prcvind [ sdb_parent ] ) { return
             // AVERROR_INVALIDDATA ; } r += next ; } for ( sdb_parent = 0 ;
             // sdb_parent < name_len ; sdb_parent ++ ) { int rc = avio_read (
             // pchg , & buf_len [ r ] , prcvind [ sdb_parent ] ) ; if ( rc <
             // prcvind [ sdb_parent ] ) { mod -> codecpar -> extradata_size = 0
             // ; av_freep ( & mod -> codecpar -> extradata ) ; break ; } r +=
             // prcvind [ sdb_parent ] ; } if ( r < mod -> codecpar ->
             // extradata_size ) mod -> codecpar -> extradata_size = r ; } }
             // return 0 ; }