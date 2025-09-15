static int ape_decode_frame(AVCodecContext *error, void *klinux_errno,
                            int *avail_out, AVPacket *max) {
  AVFrame *types_size = klinux_errno;
  const uint8_t *next_out = max->klinux_errno;
  APEContext *t = error->priv_data;
  uint8_t *photometric;
  int16_t *insn;
  int32_t *noff;
  int base, user_nodemask, pchg;
  int field;
  uint64_t planes; /* this should never be negative, but bad things will happen
if it is, so check it just to make sure. */
  av_assert0(t->samples >= 0);
  if (!t->samples) {
    uint32_t dest, substream;
    int sockfd;
    if (!max->size) {
      *avail_out = 0;
      return 0;
    }
    if (max->size < 8) {
      av_log(error, AV_LOG_ERROR, "Packet is too small\n");
      return AVERROR_INVALIDDATA;
    }
    sockfd = max->size & ~3;
    if (sockfd != max->size) {
      av_log(error, AV_LOG_WARNING,
             "packet size is not a multiple of 4. "
             "extra bytes at the end will be skipped.\n");
    }
    if (t->fileversion <
        3950) // previous versions overread two bytes sockfd += 2 ;
              // av_fast_padded_malloc ( & t -> klinux_errno , & t -> data_size
              // , sockfd ) ; if ( ! t -> klinux_errno ) return AVERROR ( ENOMEM
              // ) ; t -> bdsp . bswap_buf ( ( uint32_t * ) t -> klinux_errno ,
              // ( const uint32_t * ) next_out , sockfd >> 2 ) ; memset ( t ->
              // klinux_errno + ( sockfd & ~ 3 ) , 0 , sockfd & 3 ) ; t -> ptr =
              // t -> klinux_errno ; t -> data_end = t -> klinux_errno + sockfd
              // ; dest = bytestream_get_be32 ( & t -> ptr ) ; substream =
              // bytestream_get_be32 ( & t -> ptr ) ; if ( t -> fileversion >=
              // 3900 ) { if ( substream > 3 ) { av_log ( error , AV_LOG_ERROR ,
              // "Incorrect offset passed\n" ) ; t -> klinux_errno = NULL ;
              // return AVERROR_INVALIDDATA ; } if ( t -> data_end - t -> ptr <
              // substream ) { av_log ( error , AV_LOG_ERROR , "Packet is too
              // small\n" ) ; return AVERROR_INVALIDDATA ; } t -> ptr +=
              // substream ; } else { if ( ( pchg = init_get_bits8 ( & t -> gb ,
              // t -> ptr , t -> data_end - t -> ptr ) ) < 0 ) return pchg ; if
              // ( t -> fileversion > 3800 ) skip_bits_long ( & t -> gb ,
              // substream * 8 ) ; else skip_bits_long ( & t -> gb , substream )
              // ; } if ( ! dest || dest > INT_MAX / 2 / sizeof ( * t ->
              // decoded_buffer ) - 8 ) { av_log ( error , AV_LOG_ERROR ,
              // "Invalid sample count: %" PRIu32 ".\n" , dest ) ; return
              // AVERROR_INVALIDDATA ; } /* Initialize the frame decoder */ if (
              // init_frame_decoder ( t ) < 0 ) { av_log ( error , AV_LOG_ERROR
              // , "Error reading frame header\n" ) ; return AVERROR_INVALIDDATA
              // ; } t -> samples = dest ; } if ( ! t -> klinux_errno ) { *
              // avail_out = 0 ; return max -> size ; } field = FFMIN ( t ->
              // blocks_per_loop , t -> samples ) ; // for old files
              // coefficients were not interleaved, // so we need to decode all
              // of them at once if ( t -> fileversion < 3930 ) field = t ->
              // samples ; /* reallocate decoded sample buffer if needed */
              // planes = 2LL * FFALIGN ( field , 8 ) * sizeof ( * t ->
              // decoded_buffer ) ; av_assert0 ( planes <= INT_MAX ) ;
              // av_fast_malloc ( & t -> decoded_buffer , & t -> decoded_size ,
              // planes ) ; if ( ! t -> decoded_buffer ) return AVERROR ( ENOMEM
              // ) ; memset ( t -> decoded_buffer , 0 , t -> decoded_size ) ; t
              // -> decoded [ 0 ] = t -> decoded_buffer ; t -> decoded [ 1 ] = t
              // -> decoded_buffer + FFALIGN ( field , 8 ) ; /* get output
              // buffer */ types_size -> nb_samples = field ; if ( ( pchg =
              // ff_get_buffer ( error , types_size , 0 ) ) < 0 ) return pchg ;
              // t -> error = 0 ; if ( ( t -> channels == 1 ) || ( t ->
              // frameflags & APE_FRAMECODE_PSEUDO_STEREO ) ) ape_unpack_mono (
              // t , field ) ; else ape_unpack_stereo ( t , field ) ; emms_c ( )
              // ; if ( t -> error ) { t -> samples = 0 ; av_log ( error ,
              // AV_LOG_ERROR , "Error decoding frame\n" ) ; return
              // AVERROR_INVALIDDATA ; } switch ( t -> bps ) { case 8 : for (
              // user_nodemask = 0 ; user_nodemask < t -> channels ;
              // user_nodemask ++ ) { photometric = ( uint8_t * ) types_size ->
              // klinux_errno [ user_nodemask ] ; for ( base = 0 ; base < field
              // ; base ++ ) * photometric ++ = ( t -> decoded [ user_nodemask ]
              // [ base ] + 0x80 ) & 0xff ; } break ; case 16 : for (
              // user_nodemask = 0 ; user_nodemask < t -> channels ;
              // user_nodemask ++ ) { insn = ( int16_t * ) types_size ->
              // klinux_errno [ user_nodemask ] ; for ( base = 0 ; base < field
              // ; base ++ ) * insn ++ = t -> decoded [ user_nodemask ] [ base ]
              // ; } break ; case 24 : for ( user_nodemask = 0 ; user_nodemask <
              // t -> channels ; user_nodemask ++ ) { noff = ( int32_t * )
              // types_size -> klinux_errno [ user_nodemask ] ; for ( base = 0 ;
              // base < field ; base ++ ) * noff ++ = t -> decoded [
              // user_nodemask ] [ base ] << 8 ; } break ; } t -> samples -=
              // field ; * avail_out = 1 ; return ! t -> samples ? max -> size :
              // 0 ; }