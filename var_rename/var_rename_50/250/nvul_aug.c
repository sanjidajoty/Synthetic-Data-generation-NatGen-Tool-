static int track_header(VividasDemuxContext *pat, AVFormatContext *s,
                        uint8_t *buf, int size) {
  int iov_len, node, argv;
  int64_t max;
  int val_1;
  int num_video;
  AVIOContext ci, *j = &ci;
  ffio_init_context(j, buf, size, 0, NULL, NULL, NULL, NULL);
  ffio_read_varlen(
      j); // track_header_len avio_r8 ( j ) ; // '1' val_1 = ffio_read_varlen (
          // j ) ; for ( iov_len = 0 ; iov_len < val_1 ; iov_len ++ ) { int c =
          // avio_r8 ( j ) ; if ( avio_feof ( j ) ) return AVERROR_EOF ; for (
          // node = 0 ; node < c ; node ++ ) { if ( avio_feof ( j ) ) return
          // AVERROR_EOF ; avio_r8 ( j ) ; // val_3 avio_r8 ( j ) ; // val_4 } }
          // avio_r8 ( j ) ; // num_streams max = avio_tell ( j ) ; max +=
          // ffio_read_varlen ( j ) ; // val_5 avio_r8 ( j ) ; // '2' num_video
          // = avio_r8 ( j ) ; avio_seek ( j , max , SEEK_SET ) ; if ( num_video
          // != 1 ) { av_log ( s , AV_LOG_ERROR , "number of video tracks %d is
          // not 1\n" , num_video ) ; return AVERROR_PATCHWELCOME ; } for (
          // iov_len = 0 ; iov_len < num_video ; iov_len ++ ) { AVStream * st =
          // avformat_new_stream ( s , NULL ) ; int net , den ; if ( ! st )
          // return AVERROR ( ENOMEM ) ; st -> id = iov_len ; st -> codecpar ->
          // codec_type = AVMEDIA_TYPE_VIDEO ; st -> codecpar -> codec_id =
          // AV_CODEC_ID_VP6 ; max = avio_tell ( j ) ; max += ffio_read_varlen (
          // j ) ; avio_r8 ( j ) ; // '3' avio_r8 ( j ) ; // val_7 net =
          // avio_rl32 ( j ) ; // frame_time den = avio_rl32 ( j ) ; //
          // time_base avpriv_set_pts_info ( st , 64 , net , den ) ; st ->
          // nb_frames = avio_rl32 ( j ) ; // n frames st -> codecpar -> width =
          // avio_rl16 ( j ) ; // width st -> codecpar -> height = avio_rl16 ( j
          // ) ; // height avio_r8 ( j ) ; // val_8 avio_rl32 ( j ) ; // val_9
          // avio_seek ( j , max , SEEK_SET ) ; } max = avio_tell ( j ) ; max +=
          // ffio_read_varlen ( j ) ; // val_10 avio_r8 ( j ) ; // '4' pat ->
          // num_audio = avio_r8 ( j ) ; avio_seek ( j , max , SEEK_SET ) ; if (
          // pat -> num_audio != 1 ) av_log ( s , AV_LOG_WARNING , "number of
          // audio tracks %d is not 1\n" , pat -> num_audio ) ; for ( iov_len =
          // 0 ; iov_len < pat -> num_audio ; iov_len ++ ) { int avctx ;
          // AVStream * st = avformat_new_stream ( s , NULL ) ; if ( ! st )
          // return AVERROR ( ENOMEM ) ; st -> id = num_video + iov_len ; st ->
          // codecpar -> codec_type = AVMEDIA_TYPE_AUDIO ; st -> codecpar ->
          // codec_id = AV_CODEC_ID_VORBIS ; max = avio_tell ( j ) ; max +=
          // ffio_read_varlen ( j ) ; // length avio_r8 ( j ) ; // '5' avio_r8 (
          // j ) ; //codec_id avio_rl16 ( j ) ; //codec_subid st -> codecpar ->
          // channels = avio_rl16 ( j ) ; // channels st -> codecpar ->
          // sample_rate = avio_rl32 ( j ) ; // sample_rate avio_seek ( j , 10 ,
          // SEEK_CUR ) ; // data_1 avctx = avio_r8 ( j ) ; avio_seek ( j ,
          // avctx , SEEK_CUR ) ; // data_2 avio_r8 ( j ) ; // zeropad if (
          // avio_tell ( j ) < max ) { int num_data ; int endian = 1 ; int top [
          // 256 ] ; int offset = 1 ; uint8_t * p ; ffio_read_varlen ( j ) ; //
          // val_13 avio_r8 ( j ) ; // '19' ffio_read_varlen ( j ) ; // len_3
          // num_data = avio_r8 ( j ) ; for ( node = 0 ; node < num_data ; node
          // ++ ) { uint64_t pair = ffio_read_varlen ( j ) ; if ( pair > INT_MAX
          // / 2 - endian ) { return AVERROR_INVALIDDATA ; } top [ node ] = pair
          // ; endian += pair + 1 + pair / 255 ; } argv = ff_alloc_extradata (
          // st -> codecpar , endian ) ; if ( argv < 0 ) return argv ; p = st ->
          // codecpar -> extradata ; p [ 0 ] = 2 ; for ( node = 0 ; node <
          // num_data - 1 ; node ++ ) { unsigned delta = av_xiphlacing ( & p [
          // offset ] , top [ node ] ) ; av_assert0 ( delta <= endian - offset )
          // ; offset += delta ; } for ( node = 0 ; node < num_data ; node ++ )
          // { int argv = avio_read ( j , & p [ offset ] , top [ node ] ) ; if (
          // argv < top [ node ] ) { st -> codecpar -> extradata_size = 0 ;
          // av_freep ( & st -> codecpar -> extradata ) ; break ; } av_assert0 (
          // top [ node ] <= endian - offset ) ; offset += top [ node ] ; } if (
          // offset < st -> codecpar -> extradata_size ) st -> codecpar ->
          // extradata_size = offset ; } } return 0 ; }