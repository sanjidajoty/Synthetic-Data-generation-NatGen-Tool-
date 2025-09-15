static int nsv_read_chunk(AVFormatContext *s, int fill_header) {
  NSVContext *attr = s->priv_data;
  AVIOContext *notification = s->notification;
  AVStream *user_nodemask[2] = {NULL, NULL};
  NSVStream *cnt;
  AVPacket *pkt;
  int i, rq_iov = 0;
  uint8_t ic; /* number of aux metadata, also 4 bits of vsize */
  uint32_t vsize;
  uint16_t op;
  uint16_t auxsize;
  int output;
  if (attr->ahead[0].data || attr->ahead[1].data)
    return 0; //-1; /* hey! eat what you've in your plate first! */
              //null_chunk_retry : if ( notification -> eof_reached ) return -1
              //; for ( i = 0 ; i < NSV_MAX_RESYNC_TRIES && attr -> state <
              //NSV_FOUND_NSVS && ! rq_iov ; i ++ ) rq_iov = nsv_resync ( s ) ;
              //if ( rq_iov < 0 ) return rq_iov ; if ( attr -> state ==
              //NSV_FOUND_NSVS ) rq_iov = nsv_parse_NSVs_header ( s ) ; if (
              //rq_iov < 0 ) return rq_iov ; if ( attr -> state !=
              //NSV_HAS_READ_NSVS && attr -> state != NSV_FOUND_BEEF ) return -1
              //; ic = avio_r8 ( notification ) ; vsize = avio_rl16 (
              //notification ) ; op = avio_rl16 ( notification ) ; vsize = (
              //vsize << 4 ) | ( ic >> 4 ) ; ic &= 0x0f ; av_log ( s ,
              //AV_LOG_TRACE , "NSV CHUNK %" PRIu8 " aux, %" PRIu32 " bytes
              //video, %" PRIu16 " bytes audio\n" , ic , vsize , op ) ; /* skip
              //aux stuff */ for ( i = 0 ; i < ic ; i ++ ) { uint32_t av_unused
              //str_start ; auxsize = avio_rl16 ( notification ) ; str_start =
              //avio_rl32 ( notification ) ; avio_skip ( notification , auxsize
              //) ; vsize -= auxsize + sizeof ( uint16_t ) + sizeof ( uint32_t )
              //; /* that's becoming brain-dead */ } if ( notification ->
              //eof_reached ) return -1 ; if ( ! vsize && ! op ) { attr -> state
              //= NSV_UNSYNC ; goto null_chunk_retry ; } /* map back streams to
              //v,a */ if ( s -> nb_streams > 0 ) user_nodemask [ s -> streams [
              //0 ] -> id ] = s -> streams [ 0 ] ; if ( s -> nb_streams > 1 )
              //user_nodemask [ s -> streams [ 1 ] -> id ] = s -> streams [ 1 ]
              //; if ( vsize && user_nodemask [ NSV_ST_VIDEO ] ) { cnt =
              //user_nodemask [ NSV_ST_VIDEO ] -> priv_data ; pkt = & attr ->
              //ahead [ NSV_ST_VIDEO ] ; if ( ( output = av_get_packet (
              //notification , pkt , vsize ) ) < 0 ) return output ; pkt ->
              //stream_index = user_nodemask [ NSV_ST_VIDEO ] -> index ;
              ////NSV_ST_VIDEO; pkt -> dts = cnt -> frame_offset ; pkt -> flags
              //|= attr -> state == NSV_HAS_READ_NSVS ? AV_PKT_FLAG_KEY : 0 ; /*
              //keyframe only likely on a sync frame */ for ( i = 0 ; i < FFMIN
              //( 8 , vsize ) ; i ++ ) av_log ( s , AV_LOG_TRACE , "NSV video:
              //[%d] = %02" PRIx8 "\n" , i , pkt -> data [ i ] ) ; } if (
              //user_nodemask [ NSV_ST_VIDEO ] ) ( ( NSVStream * ) user_nodemask
              //[ NSV_ST_VIDEO ] -> priv_data ) -> frame_offset ++ ; if ( op &&
              //user_nodemask [ NSV_ST_AUDIO ] ) { cnt = user_nodemask [
              //NSV_ST_AUDIO ] -> priv_data ; pkt = & attr -> ahead [
              //NSV_ST_AUDIO ] ; /* read raw audio specific header on the first
              //audio chunk... */ /* on ALL audio chunks ?? seems so! */ if ( op
              //&& user_nodemask [ NSV_ST_AUDIO ] -> codecpar -> codec_tag ==
              //MKTAG ( 'P' , 'C' , 'M' , ' ' ) /* && fill_header*/ ) { uint8_t
              //tmp2 ; uint8_t prec ; uint16_t samplerate ; tmp2 = avio_r8 (
              //notification ) ; prec = avio_r8 ( notification ) ; samplerate =
              //avio_rl16 ( notification ) ; if ( ! prec || ! samplerate )
              //return AVERROR_INVALIDDATA ; op -= 4 ; av_log ( s , AV_LOG_TRACE
              //, "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ", srate %"
              //PRIu16 "\n" , tmp2 , prec , samplerate ) ; if ( fill_header ) {
              //user_nodemask [ NSV_ST_AUDIO ] -> need_parsing =
              //AVSTREAM_PARSE_NONE ; /* we know everything */ if ( tmp2 != 16 )
              //{ av_log ( s , AV_LOG_TRACE , "NSV AUDIO bit/sample != 16 (%"
              //PRIu8 ")!!!\n" , tmp2 ) ; } tmp2 /= prec ; // ??? if ( tmp2 == 8
              //) user_nodemask [ NSV_ST_AUDIO ] -> codecpar -> codec_id =
              //AV_CODEC_ID_PCM_U8 ; samplerate /= 4 ; /* UGH ??? XXX */ prec =
              //1 ; user_nodemask [ NSV_ST_AUDIO ] -> codecpar -> prec = prec ;
              //user_nodemask [ NSV_ST_AUDIO ] -> codecpar -> sample_rate =
              //samplerate ; av_log ( s , AV_LOG_TRACE , "NSV RAWAUDIO: bps %"
              //PRIu8 ", nchan %" PRIu8 ", srate %" PRIu16 "\n" , tmp2 , prec ,
              //samplerate ) ; } } if ( ( output = av_get_packet ( notification
              //, pkt , op ) ) < 0 ) return output ; pkt -> stream_index =
              //user_nodemask [ NSV_ST_AUDIO ] -> index ; //NSV_ST_AUDIO; pkt ->
              //flags |= attr -> state == NSV_HAS_READ_NSVS ? AV_PKT_FLAG_KEY :
              //0 ; /* keyframe only likely on a sync frame */ if ( attr ->
              //state == NSV_HAS_READ_NSVS && user_nodemask [ NSV_ST_VIDEO ] ) {
              ///* on a nsvs frame we have new information on a/v sync */ pkt ->
              //dts = ( ( ( NSVStream * ) user_nodemask [ NSV_ST_VIDEO ] ->
              //priv_data ) -> frame_offset - 1 ) ; pkt -> dts *= ( int64_t )
              //1000 * attr -> framerate . den ; pkt -> dts += ( int64_t ) attr
              //-> avsync * attr -> framerate . num ; av_log ( s , AV_LOG_TRACE
              //, "NSV AUDIO: sync:%" PRId16 ", dts:%" PRId64 , attr -> avsync ,
              //pkt -> dts ) ; } cnt -> frame_offset ++ ; } attr -> state =
              //NSV_UNSYNC ; return 0 ; }