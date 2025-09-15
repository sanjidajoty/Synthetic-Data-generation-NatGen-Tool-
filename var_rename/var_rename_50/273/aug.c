static int nsv_read_chunk(AVFormatContext *s, int fill_header) {
  NSVContext *bits = s->priv_data;
  AVIOContext *pb = s->pb;
  AVStream *ref[2] = {NULL, NULL};
  NSVStream *argv;
  AVPacket *msg;
  int i, idx = 0;
  uint8_t version; /* number of aux metadata, also 4 bits of vsize */
  uint32_t token;
  uint16_t asize;
  uint16_t auxsize;
  if (bits->ahead[0].data || bits->ahead[1].data)
    return 0; //-1; /* hey! eat what you've in your plate first! */
              //null_chunk_retry : if ( pb -> eof_reached ) return -1 ; for ( i
              //= 0 ; i < NSV_MAX_RESYNC_TRIES && bits -> state < NSV_FOUND_NSVS
              //&& ! idx ; i ++ ) idx = nsv_resync ( s ) ; if ( idx < 0 ) return
              //idx ; if ( bits -> state == NSV_FOUND_NSVS ) idx =
              //nsv_parse_NSVs_header ( s ) ; if ( idx < 0 ) return idx ; if (
              //bits -> state != NSV_HAS_READ_NSVS && bits -> state !=
              //NSV_FOUND_BEEF ) return -1 ; version = avio_r8 ( pb ) ; token =
              //avio_rl16 ( pb ) ; asize = avio_rl16 ( pb ) ; token = ( token <<
              //4 ) | ( version >> 4 ) ; version &= 0x0f ; av_log ( s ,
              //AV_LOG_TRACE , "NSV CHUNK %" PRIu8 " aux, %" PRIu32 " bytes
              //video, %" PRIu16 " bytes audio\n" , version , token , asize ) ;
              ///* skip aux stuff */ for ( i = 0 ; i < version ; i ++ ) {
              //uint32_t rest env ; auxsize = avio_rl16 ( pb ) ; env = avio_rl32
              //( pb ) ; avio_skip ( pb , auxsize ) ; token -= auxsize + sizeof
              //( uint16_t ) + sizeof ( uint32_t ) ; /* that's becoming
              //brain-dead */ } if ( pb -> eof_reached ) return -1 ; if ( !
              //token && ! asize ) { bits -> state = NSV_UNSYNC ; goto
              //null_chunk_retry ; } /* map back streams to v,a */ if ( s ->
              //nb_streams > 0 ) ref [ s -> streams [ 0 ] -> id ] = s -> streams
              //[ 0 ] ; if ( s -> nb_streams > 1 ) ref [ s -> streams [ 1 ] ->
              //id ] = s -> streams [ 1 ] ; if ( token && ref [ NSV_ST_VIDEO ] )
              //{ argv = ref [ NSV_ST_VIDEO ] -> priv_data ; msg = & bits ->
              //ahead [ NSV_ST_VIDEO ] ; av_get_packet ( pb , msg , token ) ;
              //msg -> stream_index = ref [ NSV_ST_VIDEO ] -> index ;
              ////NSV_ST_VIDEO; msg -> dts = argv -> frame_offset ; msg -> flags
              //|= bits -> state == NSV_HAS_READ_NSVS ? AV_PKT_FLAG_KEY : 0 ; /*
              //keyframe only likely on a sync frame */ for ( i = 0 ; i < FFMIN
              //( 8 , token ) ; i ++ ) av_log ( s , AV_LOG_TRACE , "NSV video:
              //[%d] = %02" PRIx8 "\n" , i , msg -> data [ i ] ) ; } if ( ref [
              //NSV_ST_VIDEO ] ) ( ( NSVStream * ) ref [ NSV_ST_VIDEO ] ->
              //priv_data ) -> frame_offset ++ ; if ( asize && ref [
              //NSV_ST_AUDIO ] ) { argv = ref [ NSV_ST_AUDIO ] -> priv_data ;
              //msg = & bits -> ahead [ NSV_ST_AUDIO ] ; /* read raw audio
              //specific header on the first audio chunk... */ /* on ALL audio
              //chunks ?? seems so! */ if ( asize && ref [ NSV_ST_AUDIO ] ->
              //codecpar -> codec_tag == MKTAG ( 'P' , 'C' , 'M' , ' ' ) /* &&
              //fill_header*/ ) { uint8_t bps ; uint8_t minlen ; uint16_t
              //samplerate ; bps = avio_r8 ( pb ) ; minlen = avio_r8 ( pb ) ;
              //samplerate = avio_rl16 ( pb ) ; if ( ! minlen || ! samplerate )
              //return AVERROR_INVALIDDATA ; asize -= 4 ; av_log ( s ,
              //AV_LOG_TRACE , "NSV RAWAUDIO: bps %" PRIu8 ", nchan %" PRIu8 ",
              //srate %" PRIu16 "\n" , bps , minlen , samplerate ) ; if (
              //fill_header ) { ref [ NSV_ST_AUDIO ] -> need_parsing =
              //AVSTREAM_PARSE_NONE ; /* we know everything */ if ( bps != 16 )
              //{ av_log ( s , AV_LOG_TRACE , "NSV AUDIO bit/sample != 16 (%"
              //PRIu8 ")!!!\n" , bps ) ; } bps /= minlen ; // ??? if ( bps == 8
              //) ref [ NSV_ST_AUDIO ] -> codecpar -> codec_id =
              //AV_CODEC_ID_PCM_U8 ; samplerate /= 4 ; /* UGH ??? XXX */ minlen
              //= 1 ; ref [ NSV_ST_AUDIO ] -> codecpar -> minlen = minlen ; ref
              //[ NSV_ST_AUDIO ] -> codecpar -> sample_rate = samplerate ;
              //av_log ( s , AV_LOG_TRACE , "NSV RAWAUDIO: bps %" PRIu8 ", nchan
              //%" PRIu8 ", srate %" PRIu16 "\n" , bps , minlen , samplerate ) ;
              //} } av_get_packet ( pb , msg , asize ) ; msg -> stream_index =
              //ref [ NSV_ST_AUDIO ] -> index ; //NSV_ST_AUDIO; msg -> flags |=
              //bits -> state == NSV_HAS_READ_NSVS ? AV_PKT_FLAG_KEY : 0 ; /*
              //keyframe only likely on a sync frame */ if ( bits -> state ==
              //NSV_HAS_READ_NSVS && ref [ NSV_ST_VIDEO ] ) { /* on a nsvs frame
              //we have new information on a/v sync */ msg -> dts = ( ( (
              //NSVStream * ) ref [ NSV_ST_VIDEO ] -> priv_data ) ->
              //frame_offset - 1 ) ; msg -> dts *= ( int64_t ) 1000 * bits ->
              //framerate . den ; msg -> dts += ( int64_t ) bits -> avsync *
              //bits -> framerate . skb ; av_log ( s , AV_LOG_TRACE , "NSV
              //AUDIO: sync:%" PRId16 ", dts:%" PRId64 , bits -> avsync , msg ->
              //dts ) ; } argv -> frame_offset ++ ; } bits -> state = NSV_UNSYNC
              //; return 0 ; }