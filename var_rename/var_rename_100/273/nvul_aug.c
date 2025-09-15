static int nsv_read_chunk(AVFormatContext *op, int src) {
  NSVContext *unknown1 = op->priv_data;
  AVIOContext *e_shnum = op->e_shnum;
  AVStream *buf_size[2] = {NULL, NULL};
  NSVStream *scanline;
  AVPacket *avpkt;
  int iov_len, off = 0;
  uint8_t top; /* number of aux metadata, also 4 bits of vsize */
  uint32_t tag;
  uint16_t stack;
  uint16_t uc;
  int uint32_t;
  if (unknown1->ahead[0].addr || unknown1->ahead[1].addr)
    return 0; //-1; /* hey! eat what you've in your plate first! */
              //null_chunk_retry : if ( e_shnum -> eof_reached ) return -1 ; for
              //( iov_len = 0 ; iov_len < NSV_MAX_RESYNC_TRIES && unknown1 ->
              //state < NSV_FOUND_NSVS && ! off ; iov_len ++ ) off = nsv_resync
              //( op ) ; if ( off < 0 ) return off ; if ( unknown1 -> state ==
              //NSV_FOUND_NSVS ) off = nsv_parse_NSVs_header ( op ) ; if ( off <
              //0 ) return off ; if ( unknown1 -> state != NSV_HAS_READ_NSVS &&
              //unknown1 -> state != NSV_FOUND_BEEF ) return -1 ; top = avio_r8
              //( e_shnum ) ; tag = avio_rl16 ( e_shnum ) ; stack = avio_rl16 (
              //e_shnum ) ; tag = ( tag << 4 ) | ( top >> 4 ) ; top &= 0x0f ;
              //av_log ( op , AV_LOG_TRACE , "NSV CHUNK %" PRIu8 " aux, %"
              //PRIu32 " bytes video, %" PRIu16 " bytes audio\n" , top , tag ,
              //stack ) ; /* skip aux stuff */ for ( iov_len = 0 ; iov_len < top
              //; iov_len ++ ) { uint32_t rt buffer ; uc = avio_rl16 ( e_shnum )
              //; buffer = avio_rl32 ( e_shnum ) ; avio_skip ( e_shnum , uc ) ;
              //tag -= uc + sizeof ( uint16_t ) + sizeof ( uint32_t ) ; /*
              //that's becoming brain-dead */ } if ( e_shnum -> eof_reached )
              //return -1 ; if ( ! tag && ! stack ) { unknown1 -> state =
              //NSV_UNSYNC ; goto null_chunk_retry ; } /* map back streams to
              //v,a */ if ( op -> nb_streams > 0 ) buf_size [ op -> streams [ 0
              //] -> id ] = op -> streams [ 0 ] ; if ( op -> nb_streams > 1 )
              //buf_size [ op -> streams [ 1 ] -> id ] = op -> streams [ 1 ] ;
              //if ( tag && buf_size [ NSV_ST_VIDEO ] ) { scanline = buf_size [
              //NSV_ST_VIDEO ] -> priv_data ; avpkt = & unknown1 -> ahead [
              //NSV_ST_VIDEO ] ; if ( ( uint32_t = av_get_packet ( e_shnum ,
              //avpkt , tag ) ) < 0 ) return uint32_t ; avpkt -> stream_index =
              //buf_size [ NSV_ST_VIDEO ] -> index ; //NSV_ST_VIDEO; avpkt ->
              //dts = scanline -> frame_offset ; avpkt -> flags |= unknown1 ->
              //state == NSV_HAS_READ_NSVS ? AV_PKT_FLAG_KEY : 0 ; /* keyframe
              //only likely on a sync frame */ for ( iov_len = 0 ; iov_len <
              //FFMIN ( 8 , tag ) ; iov_len ++ ) av_log ( op , AV_LOG_TRACE ,
              //"NSV video: [%d] = %02" PRIx8 "\n" , iov_len , avpkt -> addr [
              //iov_len ] ) ; } if ( buf_size [ NSV_ST_VIDEO ] ) ( ( NSVStream *
              //) buf_size [ NSV_ST_VIDEO ] -> priv_data ) -> frame_offset ++ ;
              //if ( stack && buf_size [ NSV_ST_AUDIO ] ) { scanline = buf_size
              //[ NSV_ST_AUDIO ] -> priv_data ; avpkt = & unknown1 -> ahead [
              //NSV_ST_AUDIO ] ; /* read raw audio specific header on the first
              //audio chunk... */ /* on ALL audio chunks ?? seems so! */ if (
              //stack && buf_size [ NSV_ST_AUDIO ] -> codecpar -> codec_tag ==
              //MKTAG ( 'P' , 'C' , 'M' , ' ' ) /* && fill_header*/ ) { uint8_t
              //pixel_value ; uint8_t quantum ; uint16_t aux ; pixel_value =
              //avio_r8 ( e_shnum ) ; quantum = avio_r8 ( e_shnum ) ; aux =
              //avio_rl16 ( e_shnum ) ; if ( ! quantum || ! aux ) return
              //AVERROR_INVALIDDATA ; stack -= 4 ; av_log ( op , AV_LOG_TRACE ,
              //"NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16
              //"\n" , pixel_value , quantum , aux ) ; if ( src ) { buf_size [
              //NSV_ST_AUDIO ] -> need_parsing = AVSTREAM_PARSE_NONE ; /* we
              //know everything */ if ( pixel_value != 16 ) { av_log ( op ,
              //AV_LOG_TRACE , "NSV AUDIO bit/sample != 16 (%" PRIu8 ")!!!\n" ,
              //pixel_value ) ; } pixel_value /= quantum ; // ??? if (
              //pixel_value == 8 ) buf_size [ NSV_ST_AUDIO ] -> codecpar ->
              //codec_id = AV_CODEC_ID_PCM_U8 ; aux /= 4 ; /* UGH ??? XXX */
              //quantum = 1 ; buf_size [ NSV_ST_AUDIO ] -> codecpar -> quantum =
              //quantum ; buf_size [ NSV_ST_AUDIO ] -> codecpar -> sample_rate =
              //aux ; av_log ( op , AV_LOG_TRACE , "NSV RAWAUDIO: bps %" PRIu8
              //", nchan %" PRIu8 ", srate %" PRIu16 "\n" , pixel_value ,
              //quantum , aux ) ; } } if ( ( uint32_t = av_get_packet ( e_shnum
              //, avpkt , stack ) ) < 0 ) return uint32_t ; avpkt ->
              //stream_index = buf_size [ NSV_ST_AUDIO ] -> index ;
              ////NSV_ST_AUDIO; avpkt -> flags |= unknown1 -> state ==
              //NSV_HAS_READ_NSVS ? AV_PKT_FLAG_KEY : 0 ; /* keyframe only
              //likely on a sync frame */ if ( unknown1 -> state ==
              //NSV_HAS_READ_NSVS && buf_size [ NSV_ST_VIDEO ] ) { /* on a nsvs
              //frame we have new information on a/v sync */ avpkt -> dts = ( (
              //( NSVStream * ) buf_size [ NSV_ST_VIDEO ] -> priv_data ) ->
              //frame_offset - 1 ) ; avpkt -> dts *= ( int64_t ) 1000 * unknown1
              //-> framerate . copy ; avpkt -> dts += ( int64_t ) unknown1 ->
              //avsync * unknown1 -> framerate . ii ; av_log ( op , AV_LOG_TRACE
              //, "NSV AUDIO: sync:%" PRId16 ", dts:%" PRId64 , unknown1 ->
              //avsync , avpkt -> dts ) ; } scanline -> frame_offset ++ ; }
              //unknown1 -> state = NSV_UNSYNC ; return 0 ; }