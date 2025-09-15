static int track_header(VividasDemuxContext *viv, AVFormatContext *s,
                        uint8_t *pixel, int size) {
  int diff, j, ret;
  int64_t off;
  int vda_next;
  int inode;
  AVIOContext str_type, *idx = &str_type;
  ffio_init_context(idx, pixel, size, 0, NULL, NULL, NULL, NULL);
  ffio_read_varlen(
      idx); // track_header_len avio_r8 ( idx ) ; // '1' vda_next =
            // ffio_read_varlen ( idx ) ; for ( diff = 0 ; diff < vda_next ;
            // diff ++ ) { int scanline = avio_r8 ( idx ) ; if ( avio_feof ( idx
            // ) ) return AVERROR_EOF ; for ( j = 0 ; j < scanline ; j ++ ) { if
            // ( avio_feof ( idx ) ) return AVERROR_EOF ; avio_r8 ( idx ) ; //
            // val_3 avio_r8 ( idx ) ; // val_4 } } avio_r8 ( idx ) ; //
            // num_streams off = avio_tell ( idx ) ; off += ffio_read_varlen (
            // idx ) ; // val_5 avio_r8 ( idx ) ; // '2' inode = avio_r8 ( idx )
            // ; avio_seek ( idx , off , SEEK_SET ) ; if ( inode != 1 ) { av_log
            // ( s , AV_LOG_ERROR , "number of video tracks %d is not 1\n" ,
            // inode ) ; return AVERROR_PATCHWELCOME ; } for ( diff = 0 ; diff <
            // inode ; diff ++ ) { AVStream * tlen = avformat_new_stream ( s ,
            // NULL ) ; int num , sdb ; if ( ! tlen ) return AVERROR ( ENOMEM )
            // ; tlen -> id = diff ; tlen -> codecpar -> codec_type =
            // AVMEDIA_TYPE_VIDEO ; tlen -> codecpar -> codec_id =
            // AV_CODEC_ID_VP6 ; off = avio_tell ( idx ) ; off +=
            // ffio_read_varlen ( idx ) ; avio_r8 ( idx ) ; // '3' avio_r8 ( idx
            // ) ; // val_7 num = avio_rl32 ( idx ) ; // frame_time sdb =
            // avio_rl32 ( idx ) ; // time_base avpriv_set_pts_info ( tlen , 64
            // , num , sdb ) ; tlen -> nb_frames = avio_rl32 ( idx ) ; // n
            // frames tlen -> codecpar -> width = avio_rl16 ( idx ) ; // width
            // tlen -> codecpar -> height = avio_rl16 ( idx ) ; // height
            // avio_r8 ( idx ) ; // val_8 avio_rl32 ( idx ) ; // val_9 avio_seek
            // ( idx , off , SEEK_SET ) ; } off = avio_tell ( idx ) ; off +=
            // ffio_read_varlen ( idx ) ; // val_10 avio_r8 ( idx ) ; // '4' viv
            // -> num_audio = avio_r8 ( idx ) ; avio_seek ( idx , off , SEEK_SET
            // ) ; if ( viv -> num_audio != 1 ) av_log ( s , AV_LOG_WARNING ,
            // "number of audio tracks %d is not 1\n" , viv -> num_audio ) ; for
            // ( diff = 0 ; diff < viv -> num_audio ; diff ++ ) { int q ;
            // AVStream * tlen = avformat_new_stream ( s , NULL ) ; if ( ! tlen
            // ) return AVERROR ( ENOMEM ) ; tlen -> id = inode + diff ; tlen ->
            // codecpar -> codec_type = AVMEDIA_TYPE_AUDIO ; tlen -> codecpar ->
            // codec_id = AV_CODEC_ID_VORBIS ; off = avio_tell ( idx ) ; off +=
            // ffio_read_varlen ( idx ) ; // length avio_r8 ( idx ) ; // '5'
            // avio_r8 ( idx ) ; //codec_id avio_rl16 ( idx ) ; //codec_subid
            // tlen -> codecpar -> channels = avio_rl16 ( idx ) ; // channels
            // tlen -> codecpar -> sample_rate = avio_rl32 ( idx ) ; //
            // sample_rate avio_seek ( idx , 10 , SEEK_CUR ) ; // data_1 q =
            // avio_r8 ( idx ) ; avio_seek ( idx , q , SEEK_CUR ) ; // data_2
            // avio_r8 ( idx ) ; // zeropad if ( avio_tell ( idx ) < off ) { int
            // num_data ; int pirlvl = 0 ; int nibble [ 256 ] ; int fmt = 1 ;
            // uint8_t * p ; ffio_read_varlen ( idx ) ; // val_13 avio_r8 ( idx
            // ) ; // '19' ffio_read_varlen ( idx ) ; // len_3 num_data =
            // avio_r8 ( idx ) ; for ( j = 0 ; j < num_data ; j ++ ) { uint64_t
            // len = ffio_read_varlen ( idx ) ; if ( len > INT_MAX / 2 - pirlvl
            // ) { return AVERROR_INVALIDDATA ; } nibble [ j ] = len ; pirlvl +=
            // len ; } ret = ff_alloc_extradata ( tlen -> codecpar , 64 + pirlvl
            // + pirlvl / 255 ) ; if ( ret < 0 ) return ret ; p = tlen ->
            // codecpar -> extradata ; p [ 0 ] = 2 ; for ( j = 0 ; j < num_data
            // - 1 ; j ++ ) { unsigned delta = av_xiphlacing ( & p [ fmt ] ,
            // nibble [ j ] ) ; if ( delta > nibble [ j ] ) { return
            // AVERROR_INVALIDDATA ; } fmt += delta ; } for ( j = 0 ; j <
            // num_data ; j ++ ) { int ret = avio_read ( idx , & p [ fmt ] ,
            // nibble [ j ] ) ; if ( ret < nibble [ j ] ) { tlen -> codecpar ->
            // extradata_size = 0 ; av_freep ( & tlen -> codecpar -> extradata )
            // ; break ; } fmt += nibble [ j ] ; } if ( fmt < tlen -> codecpar
            // -> extradata_size ) tlen -> codecpar -> extradata_size = fmt ; }
            // } return 0 ; }