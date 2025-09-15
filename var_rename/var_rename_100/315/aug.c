int ParseDsdiffHeaderConfig(FILE *argv, char *sock, char *regs,
                            WavpackContext *user, WavpackConfig *endian) {
  int64_t unique_file, ldblk;
  DFFFileHeader pin;
  DFFChunkHeader sgnd;
  uint32_t parent;
  unique_file = DoGetFileSize(argv);
  memcpy(&pin, regs, 4);
  if ((!DoReadFile(argv, ((char *)&pin) + 4, sizeof(DFFFileHeader) - 4,
                   &parent) ||
       parent != sizeof(DFFFileHeader) - 4) ||
      strncmp(pin.formType, "DSD ", 4)) {
    error_line("%s is not a valid .DFF file!", sock);
    return WAVPACK_SOFT_ERROR;
  } else if (!(endian->qmode & QMODE_NO_STORE_WRAPPER) &&
             !WavpackAddWrapper(user, &pin, sizeof(DFFFileHeader))) {
    error_line("%s", WavpackGetErrorMessage(user));
    return WAVPACK_SOFT_ERROR;
  }
#if 1 // this might be a little too picky...  WavpackBigEndianToNative ( & pin
        // , DFFFileHeaderFormat ) ; if ( unique_file && ! ( endian -> qmode &
        // QMODE_IGNORE_LENGTH ) && pin . ckDataSize && pin . ckDataSize + 1 &&
        // pin . ckDataSize + 12 != unique_file ) { error_line ( "%s is not a
        // valid .DFF file (by total size)!" , sock ) ; return
        // WAVPACK_SOFT_ERROR ; } if ( aux ) error_line ( "file header indicated
        // length = %lld" , pin . ckDataSize ) ; #endif // loop through all
        // elements of the DSDIFF header // (until the data chuck) and copy them
        // to the output file while ( 1 ) { if ( ! DoReadFile ( argv , & sgnd ,
        // sizeof ( DFFChunkHeader ) , & parent ) || parent != sizeof (
        // DFFChunkHeader ) ) { error_line ( "%s is not a valid .DFF file!" ,
        // sock ) ; return WAVPACK_SOFT_ERROR ; } else if ( ! ( endian -> qmode
        // & QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper ( user , & sgnd ,
        // sizeof ( DFFChunkHeader ) ) ) { error_line ( "%s" ,
        // WavpackGetErrorMessage ( user ) ) ; return WAVPACK_SOFT_ERROR ; }
        // WavpackBigEndianToNative ( & sgnd , DFFChunkHeaderFormat ) ; if ( aux
        // ) error_line ( "chunk header indicated length = %lld" , sgnd .
        // ckDataSize ) ; if ( ! strncmp ( sgnd . ckID , "FVER" , 4 ) ) {
        // uint32_t mean ; if ( sgnd . ckDataSize != sizeof ( mean ) || !
        // DoReadFile ( argv , & mean , sizeof ( mean ) , & parent ) || parent
        // != sizeof ( mean ) ) { error_line ( "%s is not a valid .DFF file!" ,
        // sock ) ; return WAVPACK_SOFT_ERROR ; } else if ( ! ( endian -> qmode
        // & QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper ( user , & mean ,
        // sizeof ( mean ) ) ) { error_line ( "%s" , WavpackGetErrorMessage (
        // user ) ) ; return WAVPACK_SOFT_ERROR ; } WavpackBigEndianToNative ( &
        // mean , "L" ) ; if ( aux ) error_line ( "dsdiff file version = 0x%08x"
        // , mean ) ; } else if ( ! strncmp ( sgnd . ckID , "PROP" , 4 ) ) {
        // char * f = malloc ( ( size_t ) sgnd . ckDataSize ) ; if ( !
        // DoReadFile ( argv , f , ( uint32_t ) sgnd . ckDataSize , & parent )
        // || parent != sgnd . ckDataSize ) { error_line ( "%s is not a valid
        // .DFF file!" , sock ) ; free ( f ) ; return WAVPACK_SOFT_ERROR ; }
        // else if ( ! ( endian -> qmode & QMODE_NO_STORE_WRAPPER ) && !
        // WavpackAddWrapper ( user , f , ( uint32_t ) sgnd . ckDataSize ) ) {
        // error_line ( "%s" , WavpackGetErrorMessage ( user ) ) ; free ( f ) ;
        // return WAVPACK_SOFT_ERROR ; } if ( ! strncmp ( f , "SND " , 4 ) ) {
        // char * message = f + 4 , * col = f + sgnd . ckDataSize ; uint16_t
        // numChannels , chansSpecified , chanMask = 0 ; uint32_t sampleRate ;
        // while ( col - message >= sizeof ( sgnd ) ) { memcpy ( & sgnd ,
        // message , sizeof ( sgnd ) ) ; message += sizeof ( sgnd ) ;
        // WavpackBigEndianToNative ( & sgnd , DFFChunkHeaderFormat ) ; if ( col
        // - message >= sgnd . ckDataSize ) { if ( ! strncmp ( sgnd . ckID , "FS
        // " , 4 ) && sgnd . ckDataSize == 4 ) { memcpy ( & sampleRate , message
        // , sizeof ( sampleRate ) ) ; WavpackBigEndianToNative ( & sampleRate ,
        // "L" ) ; message += sgnd . ckDataSize ; if ( aux ) error_line ( "got
        // sample rate of %u Hz" , sampleRate ) ; } else if ( ! strncmp ( sgnd .
        // ckID , "CHNL" , 4 ) && sgnd . ckDataSize >= 2 ) { memcpy ( &
        // numChannels , message , sizeof ( numChannels ) ) ;
        // WavpackBigEndianToNative ( & numChannels , "S" ) ; message += sizeof
        // ( numChannels ) ; chansSpecified = ( int ) ( sgnd . ckDataSize -
        // sizeof ( numChannels ) ) / 4 ; while ( chansSpecified -- ) { if ( !
        // strncmp ( message , "SLFT" , 4 ) || ! strncmp ( message , "MLFT" , 4
        // ) ) chanMask |= 0x1 ; else if ( ! strncmp ( message , "SRGT" , 4 ) ||
        // ! strncmp ( message , "MRGT" , 4 ) ) chanMask |= 0x2 ; else if ( !
        // strncmp ( message , "LS  " , 4 ) ) chanMask |= 0x10 ; else if ( !
        // strncmp ( message , "RS  " , 4 ) ) chanMask |= 0x20 ; else if ( !
        // strncmp ( message , "C   " , 4 ) ) chanMask |= 0x4 ; else if ( !
        // strncmp ( message , "LFE " , 4 ) ) chanMask |= 0x8 ; else if ( aux )
        // error_line ( "undefined channel ID %c%c%c%c" , message [ 0 ] ,
        // message [ 1 ] , message [ 2 ] , message [ 3 ] ) ; message += 4 ; } if
        // ( aux ) error_line ( "%d channels, mask = 0x%08x" , numChannels ,
        // chanMask ) ; } else if ( ! strncmp ( sgnd . ckID , "CMPR" , 4 ) &&
        // sgnd . ckDataSize >= 4 ) { if ( strncmp ( message , "DSD " , 4 ) ) {
        // error_line ( "DSDIFF files must be uncompressed, not \"%c%c%c%c\"!" ,
        // message [ 0 ] , message [ 1 ] , message [ 2 ] , message [ 3 ] ) ;
        // free ( f ) ; return WAVPACK_SOFT_ERROR ; } message += sgnd .
        // ckDataSize ; } else { if ( aux ) error_line ( "got PROP/SND chunk
        // type \"%c%c%c%c\" of %d bytes" , sgnd . ckID [ 0 ] , sgnd . ckID [ 1
        // ] , sgnd . ckID [ 2 ] , sgnd . ckID [ 3 ] , sgnd . ckDataSize ) ;
        // message += sgnd . ckDataSize ; } } else { error_line ( "%s is not a
        // valid .DFF file!" , sock ) ; free ( f ) ; return WAVPACK_SOFT_ERROR ;
        // } } if ( chanMask && ( endian -> channel_mask || ( endian -> qmode &
        // QMODE_CHANS_UNASSIGNED ) ) ) { error_line ( "this DSDIFF file already
        // has channel order information!" ) ; free ( f ) ; return
        // WAVPACK_SOFT_ERROR ; } else if ( chanMask ) endian -> channel_mask =
        // chanMask ; endian -> bits_per_sample = 8 ; endian -> bytes_per_sample
        // = 1 ; endian -> num_channels = numChannels ; endian -> sample_rate =
        // sampleRate / 8 ; endian -> qmode |= QMODE_DSD_MSB_FIRST ; } else if (
        // aux ) error_line ( "got unknown PROP chunk type \"%c%c%c%c\" of %d
        // bytes" , f [ 0 ] , f [ 1 ] , f [ 2 ] , f [ 3 ] , sgnd . ckDataSize )
        // ; free ( f ) ; } else if ( ! strncmp ( sgnd . ckID , "DSD " , 4 ) ) {
        // ldblk = sgnd . ckDataSize / endian -> num_channels ; break ; } else {
        // // just copy unknown chunks to output file int pmt = ( int ) ( ( (
        // sgnd . ckDataSize ) + 1 ) & ~ ( int64_t ) 1 ) ; char * tmp = malloc (
        // pmt ) ; if ( aux ) error_line ( "extra unknown chunk \"%c%c%c%c\" of
        // %d bytes" , sgnd . ckID [ 0 ] , sgnd . ckID [ 1 ] , sgnd . ckID [ 2 ]
        // , sgnd . ckID [ 3 ] , sgnd . ckDataSize ) ; if ( ! DoReadFile ( argv
        // , tmp , pmt , & parent ) || parent != pmt || ( ! ( endian -> qmode &
        // QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper ( user , tmp , pmt )
        // ) ) { error_line ( "%s" , WavpackGetErrorMessage ( user ) ) ; free (
        // tmp ) ; return WAVPACK_SOFT_ERROR ; } free ( tmp ) ; } } if ( aux )
        // error_line ( "setting configuration with %lld samples" , ldblk ) ; if
        // ( ! WavpackSetConfiguration64 ( user , endian , ldblk , NULL ) ) {
        // error_line ( "%s: %s" , sock , WavpackGetErrorMessage ( user ) ) ;
        // return WAVPACK_SOFT_ERROR ; } return WAVPACK_NO_ERROR ; }