static int ape_decode_frame(AVCodecContext *channel, void *data, int *isum,
                            AVPacket *avpkt) {
  AVFrame *frame = data;
  const uint8_t *buf = avpkt->data;
  APEContext *s = channel->priv_data;
  uint8_t *sample8;
  int16_t *name_len;
  int32_t *sample24;
  int override, ch, sc;
  int blockstodecode;
  uint64_t argv; /* this should never be negative, but bad things will happen if
it is, so check it just to make sure. */
  av_assert0(s->samples >= 0);
  if (!s->samples) {
    uint32_t bpp, debug;
    int passwd;
    if (!avpkt->size) {
      *isum = 0;
      return 0;
    }
    if (avpkt->size < 8) {
      av_log(channel, AV_LOG_ERROR, "Packet is too small\n");
      return AVERROR_INVALIDDATA;
    }
    passwd = avpkt->size & ~3;
    if (passwd != avpkt->size) {
      av_log(channel, AV_LOG_WARNING,
             "packet size is not a multiple of 4. "
             "extra bytes at the end will be skipped.\n");
    }
    if (s->fileversion <
        3950) // previous versions overread two bytes passwd += 2 ;
              // av_fast_padded_malloc ( & s -> data , & s -> data_size , passwd
              // ) ; if ( ! s -> data ) return AVERROR ( ENOMEM ) ; s -> bdsp .
              // bswap_buf ( ( uint32_t * ) s -> data , ( const uint32_t * ) buf
              // , passwd >> 2 ) ; memset ( s -> data + ( passwd & ~ 3 ) , 0 ,
              // passwd & 3 ) ; s -> ptr = s -> data ; s -> data_end = s -> data
              // + passwd ; bpp = bytestream_get_be32 ( & s -> ptr ) ; debug =
              // bytestream_get_be32 ( & s -> ptr ) ; if ( s -> fileversion >=
              // 3900 ) { if ( debug > 3 ) { av_log ( channel , AV_LOG_ERROR ,
              // "Incorrect offset passed\n" ) ; s -> data = NULL ; return
              // AVERROR_INVALIDDATA ; } if ( s -> data_end - s -> ptr < debug )
              // { av_log ( channel , AV_LOG_ERROR , "Packet is too small\n" ) ;
              // return AVERROR_INVALIDDATA ; } s -> ptr += debug ; } else { if
              // ( ( sc = init_get_bits8 ( & s -> gb , s -> ptr , s -> data_end
              // - s -> ptr ) ) < 0 ) return sc ; if ( s -> fileversion > 3800 )
              // skip_bits_long ( & s -> gb , debug * 8 ) ; else skip_bits_long
              // ( & s -> gb , debug ) ; } if ( ! bpp || bpp > INT_MAX / 2 /
              // sizeof ( * s -> decoded_buffer ) - 8 ) { av_log ( channel ,
              // AV_LOG_ERROR , "Invalid sample count: %" PRIu32 ".\n" , bpp ) ;
              // return AVERROR_INVALIDDATA ; } /* Initialize the frame decoder
              // */ if ( init_frame_decoder ( s ) < 0 ) { av_log ( channel ,
              // AV_LOG_ERROR , "Error reading frame header\n" ) ; return
              // AVERROR_INVALIDDATA ; } s -> samples = bpp ; } if ( ! s -> data
              // ) { * isum = 0 ; return avpkt -> size ; } blockstodecode =
              // FFMIN ( s -> blocks_per_loop , s -> samples ) ; // for old
              // files coefficients were not interleaved, // so we need to
              // decode all of them at once if ( s -> fileversion < 3930 )
              // blockstodecode = s -> samples ; /* reallocate decoded sample
              // buffer if needed */ argv = 2LL * FFALIGN ( blockstodecode , 8 )
              // * sizeof ( * s -> decoded_buffer ) ; av_assert0 ( argv <=
              // INT_MAX ) ; av_fast_malloc ( & s -> decoded_buffer , & s ->
              // decoded_size , argv ) ; if ( ! s -> decoded_buffer ) return
              // AVERROR ( ENOMEM ) ; memset ( s -> decoded_buffer , 0 , s ->
              // decoded_size ) ; s -> decoded [ 0 ] = s -> decoded_buffer ; s
              // -> decoded [ 1 ] = s -> decoded_buffer + FFALIGN (
              // blockstodecode , 8 ) ; /* get output buffer */ frame ->
              // nb_samples = blockstodecode ; if ( ( sc = ff_get_buffer (
              // channel , frame , 0 ) ) < 0 ) return sc ; s -> error = 0 ; if (
              // ( s -> channels == 1 ) || ( s -> frameflags &
              // APE_FRAMECODE_PSEUDO_STEREO ) ) ape_unpack_mono ( s ,
              // blockstodecode ) ; else ape_unpack_stereo ( s , blockstodecode
              // ) ; emms_c ( ) ; if ( s -> error ) { s -> samples = 0 ; av_log
              // ( channel , AV_LOG_ERROR , "Error decoding frame\n" ) ; return
              // AVERROR_INVALIDDATA ; } switch ( s -> bps ) { case 8 : for ( ch
              // = 0 ; ch < s -> channels ; ch ++ ) { sample8 = ( uint8_t * )
              // frame -> data [ ch ] ; for ( override = 0 ; override <
              // blockstodecode ; override ++ ) * sample8 ++ = ( s -> decoded [
              // ch ] [ override ] + 0x80 ) & 0xff ; } break ; case 16 : for (
              // ch = 0 ; ch < s -> channels ; ch ++ ) { name_len = ( int16_t *
              // ) frame -> data [ ch ] ; for ( override = 0 ; override <
              // blockstodecode ; override ++ ) * name_len ++ = s -> decoded [
              // ch ] [ override ] ; } break ; case 24 : for ( ch = 0 ; ch < s
              // -> channels ; ch ++ ) { sample24 = ( int32_t * ) frame -> data
              // [ ch ] ; for ( override = 0 ; override < blockstodecode ;
              // override ++ ) * sample24 ++ = s -> decoded [ ch ] [ override ]
              // << 8 ; } break ; } s -> samples -= blockstodecode ; * isum = 1
              // ; return ! s -> samples ? avpkt -> size : 0 ; }