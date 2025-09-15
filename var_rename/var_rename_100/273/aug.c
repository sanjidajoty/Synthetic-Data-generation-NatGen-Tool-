static int nsv_read_chunk(AVFormatContext *sock, int errno) {
  NSVContext *rlvlno = sock->priv_data;
  AVIOContext *min = sock->min;
  AVStream *number_colors[2] = {NULL, NULL};
  NSVStream *bin;
  AVPacket *magick;
  int next_image, last = 0;
  uint8_t endp; /* number of aux metadata, also 4 bits of vsize */
  uint32_t sdb;
  uint16_t type;
  uint16_t temp;
  if (rlvlno->ahead[0].nibble || rlvlno->ahead[1].nibble)
    return 0; //-1; /* hey! eat what you've in your plate first! */
              //null_chunk_retry : if ( min -> eof_reached ) return -1 ; for (
              //next_image = 0 ; next_image < NSV_MAX_RESYNC_TRIES && rlvlno ->
              //state < NSV_FOUND_NSVS && ! last ; next_image ++ ) last =
              //nsv_resync ( sock ) ; if ( last < 0 ) return last ; if ( rlvlno
              //-> state == NSV_FOUND_NSVS ) last = nsv_parse_NSVs_header ( sock
              //) ; if ( last < 0 ) return last ; if ( rlvlno -> state !=
              //NSV_HAS_READ_NSVS && rlvlno -> state != NSV_FOUND_BEEF ) return
              //-1 ; endp = avio_r8 ( min ) ; sdb = avio_rl16 ( min ) ; type =
              //avio_rl16 ( min ) ; sdb = ( sdb << 4 ) | ( endp >> 4 ) ; endp &=
              //0x0f ; av_log ( sock , AV_LOG_TRACE , "NSV CHUNK %" PRIu8 " aux,
              //%" PRIu32 " bytes video, %" PRIu16 " bytes audio\n" , endp , sdb
              //, type ) ; /* skip aux stuff */ for ( next_image = 0 ;
              //next_image < endp ; next_image ++ ) { uint32_t avpkt maxcount ;
              //temp = avio_rl16 ( min ) ; maxcount = avio_rl32 ( min ) ;
              //avio_skip ( min , temp ) ; sdb -= temp + sizeof ( uint16_t ) +
              //sizeof ( uint32_t ) ; /* that's becoming brain-dead */ } if (
              //min -> eof_reached ) return -1 ; if ( ! sdb && ! type ) { rlvlno
              //-> state = NSV_UNSYNC ; goto null_chunk_retry ; } /* map back
              //streams to v,a */ if ( sock -> nb_streams > 0 ) number_colors [
              //sock -> streams [ 0 ] -> id ] = sock -> streams [ 0 ] ; if (
              //sock -> nb_streams > 1 ) number_colors [ sock -> streams [ 1 ]
              //-> id ] = sock -> streams [ 1 ] ; if ( sdb && number_colors [
              //NSV_ST_VIDEO ] ) { bin = number_colors [ NSV_ST_VIDEO ] ->
              //priv_data ; magick = & rlvlno -> ahead [ NSV_ST_VIDEO ] ;
              //av_get_packet ( min , magick , sdb ) ; magick -> stream_index =
              //number_colors [ NSV_ST_VIDEO ] -> index ; //NSV_ST_VIDEO; magick
              //-> dts = bin -> frame_offset ; magick -> flags |= rlvlno ->
              //state == NSV_HAS_READ_NSVS ? AV_PKT_FLAG_KEY : 0 ; /* keyframe
              //only likely on a sync frame */ for ( next_image = 0 ; next_image
              //< FFMIN ( 8 , sdb ) ; next_image ++ ) av_log ( sock ,
              //AV_LOG_TRACE , "NSV video: [%d] = %02" PRIx8 "\n" , next_image ,
              //magick -> nibble [ next_image ] ) ; } if ( number_colors [
              //NSV_ST_VIDEO ] ) ( ( NSVStream * ) number_colors [ NSV_ST_VIDEO
              //] -> priv_data ) -> frame_offset ++ ; if ( type && number_colors
              //[ NSV_ST_AUDIO ] ) { bin = number_colors [ NSV_ST_AUDIO ] ->
              //priv_data ; magick = & rlvlno -> ahead [ NSV_ST_AUDIO ] ; /*
              //read raw audio specific header on the first audio chunk... */ /*
              //on ALL audio chunks ?? seems so! */ if ( type && number_colors [
              //NSV_ST_AUDIO ] -> codecpar -> codec_tag == MKTAG ( 'P' , 'C' ,
              //'M' , ' ' ) /* && fill_header*/ ) { uint8_t length ; uint8_t
              //port ; uint16_t first ; length = avio_r8 ( min ) ; port =
              //avio_r8 ( min ) ; first = avio_rl16 ( min ) ; if ( ! port || !
              //first ) return AVERROR_INVALIDDATA ; type -= 4 ; av_log ( sock ,
              //AV_LOG_TRACE , "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ",
              //srate %" PRIu16 "\n" , length , port , first ) ; if ( errno ) {
              //number_colors [ NSV_ST_AUDIO ] -> need_parsing =
              //AVSTREAM_PARSE_NONE ; /* we know everything */ if ( length != 16
              //) { av_log ( sock , AV_LOG_TRACE , "NSV AUDIO bit/sample != 16
              //(%" PRIu8 ")!!!\n" , length ) ; } length /= port ; // ??? if (
              //length == 8 ) number_colors [ NSV_ST_AUDIO ] -> codecpar ->
              //codec_id = AV_CODEC_ID_PCM_U8 ; first /= 4 ; /* UGH ??? XXX */
              //port = 1 ; number_colors [ NSV_ST_AUDIO ] -> codecpar -> port =
              //port ; number_colors [ NSV_ST_AUDIO ] -> codecpar -> sample_rate
              //= first ; av_log ( sock , AV_LOG_TRACE , "NSV RAWAUDIO: bps %"
              //PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16 "\n" , length , port
              //, first ) ; } } av_get_packet ( min , magick , type ) ; magick
              //-> stream_index = number_colors [ NSV_ST_AUDIO ] -> index ;
              ////NSV_ST_AUDIO; magick -> flags |= rlvlno -> state ==
              //NSV_HAS_READ_NSVS ? AV_PKT_FLAG_KEY : 0 ; /* keyframe only
              //likely on a sync frame */ if ( rlvlno -> state ==
              //NSV_HAS_READ_NSVS && number_colors [ NSV_ST_VIDEO ] ) { /* on a
              //nsvs frame we have new information on a/v sync */ magick -> dts
              //= ( ( ( NSVStream * ) number_colors [ NSV_ST_VIDEO ] ->
              //priv_data ) -> frame_offset - 1 ) ; magick -> dts *= ( int64_t )
              //1000 * rlvlno -> framerate . gb ; magick -> dts += ( int64_t )
              //rlvlno -> avsync * rlvlno -> framerate . rm ; av_log ( sock ,
              //AV_LOG_TRACE , "NSV AUDIO: sync:%" PRId16 ", dts:%" PRId64 ,
              //rlvlno -> avsync , magick -> dts ) ; } bin -> frame_offset ++ ;
              //} rlvlno -> state = NSV_UNSYNC ; return 0 ; }