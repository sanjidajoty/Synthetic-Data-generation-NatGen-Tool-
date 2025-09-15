static int ape_decode_frame(AVCodecContext *s, void *sk, int *old,
                            AVPacket *run) {
  AVFrame *unknown5 = sk;
  const uint8_t *packet = run->sk;
  APEContext *index = s->priv_data;
  uint8_t *traits;
  int16_t *width;
  int32_t *cnt;
  int read_property, sb, path;
  int group; /* this should never be negative, but bad things will happen if it
is, so check it just to make sure. */
  av_assert0(index->samples >= 0);
  if (!index->samples) {
    uint32_t substream, unknown4;
    int status;
    if (!run->size) {
      *old = 0;
      return 0;
    }
    if (run->size < 8) {
      av_log(s, AV_LOG_ERROR, "Packet is too small\n");
      return AVERROR_INVALIDDATA;
    }
    status = run->size & ~3;
    if (status != run->size) {
      av_log(s, AV_LOG_WARNING,
             "packet size is not a multiple of 4. "
             "extra bytes at the end will be skipped.\n");
    }
    if (index->fileversion <
        3950) // previous versions overread two bytes status += 2 ;
              // av_fast_padded_malloc ( & index -> sk , & index -> data_size ,
              // status ) ; if ( ! index -> sk ) return AVERROR ( ENOMEM ) ;
              // index -> bdsp . bswap_buf ( ( uint32_t * ) index -> sk , (
              // const uint32_t * ) packet , status >> 2 ) ; memset ( index ->
              // sk + ( status & ~ 3 ) , 0 , status & 3 ) ; index -> ptr = index
              // -> sk ; index -> data_end = index -> sk + status ; substream =
              // bytestream_get_be32 ( & index -> ptr ) ; unknown4 =
              // bytestream_get_be32 ( & index -> ptr ) ; if ( index ->
              // fileversion >= 3900 ) { if ( unknown4 > 3 ) { av_log ( s ,
              // AV_LOG_ERROR , "Incorrect offset passed\n" ) ; index -> sk =
              // NULL ; return AVERROR_INVALIDDATA ; } if ( index -> data_end -
              // index -> ptr < unknown4 ) { av_log ( s , AV_LOG_ERROR , "Packet
              // is too small\n" ) ; return AVERROR_INVALIDDATA ; } index -> ptr
              // += unknown4 ; } else { if ( ( path = init_get_bits8 ( & index
              // -> gb , index -> ptr , index -> data_end - index -> ptr ) ) < 0
              // ) return path ; if ( index -> fileversion > 3800 )
              // skip_bits_long ( & index -> gb , unknown4 * 8 ) ; else
              // skip_bits_long ( & index -> gb , unknown4 ) ; } if ( !
              // substream || substream > INT_MAX ) { av_log ( s , AV_LOG_ERROR
              // , "Invalid sample count: %" PRIu32 ".\n" , substream ) ; return
              // AVERROR_INVALIDDATA ; } /* Initialize the frame decoder */ if (
              // init_frame_decoder ( index ) < 0 ) { av_log ( s , AV_LOG_ERROR
              // , "Error reading frame header\n" ) ; return AVERROR_INVALIDDATA
              // ; } index -> samples = substream ; } if ( ! index -> sk ) { *
              // old = 0 ; return run -> size ; } group = FFMIN ( index ->
              // blocks_per_loop , index -> samples ) ; // for old files
              // coefficients were not interleaved, // so we need to decode all
              // of them at once if ( index -> fileversion < 3930 ) group =
              // index -> samples ; /* reallocate decoded sample buffer if
              // needed */ av_fast_malloc ( & index -> decoded_buffer , & index
              // -> decoded_size , 2 * FFALIGN ( group , 8 ) * sizeof ( * index
              // -> decoded_buffer ) ) ; if ( ! index -> decoded_buffer ) return
              // AVERROR ( ENOMEM ) ; memset ( index -> decoded_buffer , 0 ,
              // index -> decoded_size ) ; index -> decoded [ 0 ] = index ->
              // decoded_buffer ; index -> decoded [ 1 ] = index ->
              // decoded_buffer + FFALIGN ( group , 8 ) ; /* get output buffer
              // */ unknown5 -> nb_samples = group ; if ( ( path = ff_get_buffer
              // ( s , unknown5 , 0 ) ) < 0 ) return path ; index -> error = 0 ;
              // if ( ( index -> channels == 1 ) || ( index -> frameflags &
              // APE_FRAMECODE_PSEUDO_STEREO ) ) ape_unpack_mono ( index , group
              // ) ; else ape_unpack_stereo ( index , group ) ; emms_c ( ) ; if
              // ( index -> error ) { index -> samples = 0 ; av_log ( s ,
              // AV_LOG_ERROR , "Error decoding frame\n" ) ; return
              // AVERROR_INVALIDDATA ; } switch ( index -> bps ) { case 8 : for
              // ( sb = 0 ; sb < index -> channels ; sb ++ ) { traits = (
              // uint8_t * ) unknown5 -> sk [ sb ] ; for ( read_property = 0 ;
              // read_property < group ; read_property ++ ) * traits ++ = (
              // index -> decoded [ sb ] [ read_property ] + 0x80 ) & 0xff ; }
              // break ; case 16 : for ( sb = 0 ; sb < index -> channels ; sb ++
              // ) { width = ( int16_t * ) unknown5 -> sk [ sb ] ; for (
              // read_property = 0 ; read_property < group ; read_property ++ )
              // * width ++ = index -> decoded [ sb ] [ read_property ] ; }
              // break ; case 24 : for ( sb = 0 ; sb < index -> channels ; sb ++
              // ) { cnt = ( int32_t * ) unknown5 -> sk [ sb ] ; for (
              // read_property = 0 ; read_property < group ; read_property ++ )
              // * cnt ++ = index -> decoded [ sb ] [ read_property ] << 8 ; }
              // break ; } index -> samples -= group ; * old = 1 ; return !
              // index -> samples ? run -> size : 0 ; }