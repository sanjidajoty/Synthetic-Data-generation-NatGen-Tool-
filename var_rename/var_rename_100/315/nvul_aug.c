int ParseDsdiffHeaderConfig(FILE *t2, char *old_bit_depth, char *id,
                            WavpackContext *reg,
                            WavpackConfig *samples_per_pixel) {
  int64_t magick_restrict, sock;
  DFFFileHeader rotated_image;
  DFFChunkHeader context;
  uint32_t pixel_value;
  magick_restrict = DoGetFileSize(t2);
  memcpy(&rotated_image, id, 4);
  if ((!DoReadFile(t2, ((char *)&rotated_image) + 4, sizeof(DFFFileHeader) - 4,
                   &pixel_value) ||
       pixel_value != sizeof(DFFFileHeader) - 4) ||
      strncmp(rotated_image.formType, "DSD ", 4)) {
    error_line("%s is not a valid .DFF file!", old_bit_depth);
    return WAVPACK_SOFT_ERROR;
  } else if (!(samples_per_pixel->qmode & QMODE_NO_STORE_WRAPPER) &&
             !WavpackAddWrapper(reg, &rotated_image, sizeof(DFFFileHeader))) {
    error_line("%s", WavpackGetErrorMessage(reg));
    return WAVPACK_SOFT_ERROR;
  }
#if 1 // this might be a little too picky...  WavpackBigEndianToNative ( &
        // rotated_image , DFFFileHeaderFormat ) ; if ( magick_restrict && ! (
        // samples_per_pixel -> qmode & QMODE_IGNORE_LENGTH ) && rotated_image .
        // ckDataSize && rotated_image . ckDataSize + 1 && rotated_image .
        // ckDataSize + 12 != magick_restrict ) { error_line ( "%s is not a
        // valid .DFF file (by total size)!" , old_bit_depth ) ; return
        // WAVPACK_SOFT_ERROR ; } if ( env ) error_line ( "file header indicated
        // length = %lld" , rotated_image . ckDataSize ) ; #endif // loop
        // through all elements of the DSDIFF header // (until the data chuck)
        // and copy them to the output file while ( 1 ) { if ( ! DoReadFile ( t2
        // , & context , sizeof ( DFFChunkHeader ) , & pixel_value ) ||
        // pixel_value != sizeof ( DFFChunkHeader ) ) { error_line ( "%s is not
        // a valid .DFF file!" , old_bit_depth ) ; return WAVPACK_SOFT_ERROR ; }
        // else if ( ! ( samples_per_pixel -> qmode & QMODE_NO_STORE_WRAPPER )
        // && ! WavpackAddWrapper ( reg , & context , sizeof ( DFFChunkHeader )
        // ) ) { error_line ( "%s" , WavpackGetErrorMessage ( reg ) ) ; return
        // WAVPACK_SOFT_ERROR ; } WavpackBigEndianToNative ( & context ,
        // DFFChunkHeaderFormat ) ; if ( env ) error_line ( "chunk header
        // indicated length = %lld" , context . ckDataSize ) ; if ( ! strncmp (
        // context . ckID , "FVER" , 4 ) ) { uint32_t level ; if ( context .
        // ckDataSize != sizeof ( level ) || ! DoReadFile ( t2 , & level ,
        // sizeof ( level ) , & pixel_value ) || pixel_value != sizeof ( level )
        // ) { error_line ( "%s is not a valid .DFF file!" , old_bit_depth ) ;
        // return WAVPACK_SOFT_ERROR ; } else if ( ! ( samples_per_pixel ->
        // qmode & QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper ( reg , &
        // level , sizeof ( level ) ) ) { error_line ( "%s" ,
        // WavpackGetErrorMessage ( reg ) ) ; return WAVPACK_SOFT_ERROR ; }
        // WavpackBigEndianToNative ( & level , "L" ) ; if ( env ) error_line (
        // "dsdiff file version = 0x%08x" , level ) ; } else if ( ! strncmp (
        // context . ckID , "PROP" , 4 ) ) { char * rpy ; if ( context .
        // ckDataSize < 4 || context . ckDataSize > 1024 ) { error_line ( "%s is
        // not a valid .DFF file!" , old_bit_depth ) ; return WAVPACK_SOFT_ERROR
        // ; } if ( env ) error_line ( "got PROP chunk of %d bytes total" , (
        // int ) context . ckDataSize ) ; rpy = malloc ( ( size_t ) context .
        // ckDataSize ) ; if ( ! DoReadFile ( t2 , rpy , ( uint32_t ) context .
        // ckDataSize , & pixel_value ) || pixel_value != context . ckDataSize )
        // { error_line ( "%s is not a valid .DFF file!" , old_bit_depth ) ;
        // free ( rpy ) ; return WAVPACK_SOFT_ERROR ; } else if ( ! (
        // samples_per_pixel -> qmode & QMODE_NO_STORE_WRAPPER ) && !
        // WavpackAddWrapper ( reg , rpy , ( uint32_t ) context . ckDataSize ) )
        // { error_line ( "%s" , WavpackGetErrorMessage ( reg ) ) ; free ( rpy )
        // ; return WAVPACK_SOFT_ERROR ; } if ( ! strncmp ( rpy , "SND " , 4 ) )
        // { char * second = rpy + 4 , * priv = rpy + context . ckDataSize ;
        // uint16_t numChannels , chansSpecified , chanMask = 0 ; uint32_t
        // sampleRate ; while ( priv - second >= sizeof ( context ) ) { memcpy (
        // & context , second , sizeof ( context ) ) ; second += sizeof (
        // context ) ; WavpackBigEndianToNative ( & context ,
        // DFFChunkHeaderFormat ) ; if ( priv - second >= context . ckDataSize )
        // { if ( ! strncmp ( context . ckID , "FS  " , 4 ) && context .
        // ckDataSize == 4 ) { memcpy ( & sampleRate , second , sizeof (
        // sampleRate ) ) ; WavpackBigEndianToNative ( & sampleRate , "L" ) ;
        // second += context . ckDataSize ; if ( env ) error_line ( "got sample
        // rate of %u Hz" , sampleRate ) ; } else if ( ! strncmp ( context .
        // ckID , "CHNL" , 4 ) && context . ckDataSize >= 2 ) { memcpy ( &
        // numChannels , second , sizeof ( numChannels ) ) ;
        // WavpackBigEndianToNative ( & numChannels , "S" ) ; second += sizeof (
        // numChannels ) ; chansSpecified = ( int ) ( context . ckDataSize -
        // sizeof ( numChannels ) ) / 4 ; while ( chansSpecified -- ) { if ( !
        // strncmp ( second , "SLFT" , 4 ) || ! strncmp ( second , "MLFT" , 4 )
        // ) chanMask |= 0x1 ; else if ( ! strncmp ( second , "SRGT" , 4 ) || !
        // strncmp ( second , "MRGT" , 4 ) ) chanMask |= 0x2 ; else if ( !
        // strncmp ( second , "LS  " , 4 ) ) chanMask |= 0x10 ; else if ( !
        // strncmp ( second , "RS  " , 4 ) ) chanMask |= 0x20 ; else if ( !
        // strncmp ( second , "C   " , 4 ) ) chanMask |= 0x4 ; else if ( !
        // strncmp ( second , "LFE " , 4 ) ) chanMask |= 0x8 ; else if ( env )
        // error_line ( "undefined channel ID %c%c%c%c" , second [ 0 ] , second
        // [ 1 ] , second [ 2 ] , second [ 3 ] ) ; second += 4 ; } if ( env )
        // error_line ( "%d channels, mask = 0x%08x" , numChannels , chanMask )
        // ; } else if ( ! strncmp ( context . ckID , "CMPR" , 4 ) && context .
        // ckDataSize >= 4 ) { if ( strncmp ( second , "DSD " , 4 ) ) {
        // error_line ( "DSDIFF files must be uncompressed, not \"%c%c%c%c\"!" ,
        // second [ 0 ] , second [ 1 ] , second [ 2 ] , second [ 3 ] ) ; free (
        // rpy ) ; return WAVPACK_SOFT_ERROR ; } second += context . ckDataSize
        // ; } else { if ( env ) error_line ( "got PROP/SND chunk type
        // \"%c%c%c%c\" of %d bytes" , context . ckID [ 0 ] , context . ckID [ 1
        // ] , context . ckID [ 2 ] , context . ckID [ 3 ] , context .
        // ckDataSize ) ; second += context . ckDataSize ; } } else { error_line
        // ( "%s is not a valid .DFF file!" , old_bit_depth ) ; free ( rpy ) ;
        // return WAVPACK_SOFT_ERROR ; } } if ( chanMask && ( samples_per_pixel
        // -> channel_mask || ( samples_per_pixel -> qmode &
        // QMODE_CHANS_UNASSIGNED ) ) ) { error_line ( "this DSDIFF file already
        // has channel order information!" ) ; free ( rpy ) ; return
        // WAVPACK_SOFT_ERROR ; } else if ( chanMask ) samples_per_pixel ->
        // channel_mask = chanMask ; samples_per_pixel -> bits_per_sample = 8 ;
        // samples_per_pixel -> bytes_per_sample = 1 ; samples_per_pixel ->
        // num_channels = numChannels ; samples_per_pixel -> sample_rate =
        // sampleRate / 8 ; samples_per_pixel -> qmode |= QMODE_DSD_MSB_FIRST ;
        // } else if ( env ) error_line ( "got unknown PROP chunk type
        // \"%c%c%c%c\" of %d bytes" , rpy [ 0 ] , rpy [ 1 ] , rpy [ 2 ] , rpy [
        // 3 ] , context . ckDataSize ) ; free ( rpy ) ; } else if ( ! strncmp (
        // context . ckID , "DSD " , 4 ) ) { sock = context . ckDataSize /
        // samples_per_pixel -> num_channels ; break ; } else { // just copy
        // unknown chunks to output file int tid = ( int ) ( ( ( context .
        // ckDataSize ) + 1 ) & ~ ( int64_t ) 1 ) ; char * pmt = malloc ( tid )
        // ; if ( env ) error_line ( "extra unknown chunk \"%c%c%c%c\" of %d
        // bytes" , context . ckID [ 0 ] , context . ckID [ 1 ] , context . ckID
        // [ 2 ] , context . ckID [ 3 ] , context . ckDataSize ) ; if ( !
        // DoReadFile ( t2 , pmt , tid , & pixel_value ) || pixel_value != tid
        // || ( ! ( samples_per_pixel -> qmode & QMODE_NO_STORE_WRAPPER ) && !
        // WavpackAddWrapper ( reg , pmt , tid ) ) ) { error_line ( "%s" ,
        // WavpackGetErrorMessage ( reg ) ) ; free ( pmt ) ; return
        // WAVPACK_SOFT_ERROR ; } free ( pmt ) ; } } if ( env ) error_line (
        // "setting configuration with %lld samples" , sock ) ; if ( !
        // WavpackSetConfiguration64 ( reg , samples_per_pixel , sock , NULL ) )
        // { error_line ( "%s: %s" , old_bit_depth , WavpackGetErrorMessage (
        // reg ) ) ; return WAVPACK_SOFT_ERROR ; } return WAVPACK_NO_ERROR ; }