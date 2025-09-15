int ParseDsdiffHeaderConfig(FILE *infile, char *magick, char *pc,
                            WavpackContext *ssize_t, WavpackConfig *vma) {
  int64_t infilesize, total_samples;
  DFFFileHeader dff_file_header;
  DFFChunkHeader mng_info;
  uint32_t tv_usec;
  infilesize = DoGetFileSize(infile);
  memcpy(&dff_file_header, pc, 4);
  if ((!DoReadFile(infile, ((char *)&dff_file_header) + 4,
                   sizeof(DFFFileHeader) - 4, &tv_usec) ||
       tv_usec != sizeof(DFFFileHeader) - 4) ||
      strncmp(dff_file_header.formType, "DSD ", 4)) {
    error_line("%s is not a valid .DFF file!", magick);
    return WAVPACK_SOFT_ERROR;
  } else if (!(vma->qmode & QMODE_NO_STORE_WRAPPER) &&
             !WavpackAddWrapper(ssize_t, &dff_file_header,
                                sizeof(DFFFileHeader))) {
    error_line("%s", WavpackGetErrorMessage(ssize_t));
    return WAVPACK_SOFT_ERROR;
  }
#if 1 // this might be a little too picky...  WavpackBigEndianToNative ( &
        // dff_file_header , DFFFileHeaderFormat ) ; if ( infilesize && ! ( vma
        // -> qmode & QMODE_IGNORE_LENGTH ) && dff_file_header . ckDataSize &&
        // dff_file_header . ckDataSize + 1 && dff_file_header . ckDataSize + 12
        // != infilesize ) { error_line ( "%s is not a valid .DFF file (by total
        // size)!" , magick ) ; return WAVPACK_SOFT_ERROR ; } if ( dest )
        // error_line ( "file header indicated length = %lld" , dff_file_header
        // . ckDataSize ) ; #endif // loop through all elements of the DSDIFF
        // header // (until the data chuck) and copy them to the output file
        // while ( 1 ) { if ( ! DoReadFile ( infile , & mng_info , sizeof (
        // DFFChunkHeader ) , & tv_usec ) || tv_usec != sizeof ( DFFChunkHeader
        // ) ) { error_line ( "%s is not a valid .DFF file!" , magick ) ; return
        // WAVPACK_SOFT_ERROR ; } else if ( ! ( vma -> qmode &
        // QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper ( ssize_t , &
        // mng_info , sizeof ( DFFChunkHeader ) ) ) { error_line ( "%s" ,
        // WavpackGetErrorMessage ( ssize_t ) ) ; return WAVPACK_SOFT_ERROR ; }
        // WavpackBigEndianToNative ( & mng_info , DFFChunkHeaderFormat ) ; if (
        // dest ) error_line ( "chunk header indicated length = %lld" , mng_info
        // . ckDataSize ) ; if ( ! strncmp ( mng_info . ckID , "FVER" , 4 ) ) {
        // uint32_t debug ; if ( mng_info . ckDataSize != sizeof ( debug ) || !
        // DoReadFile ( infile , & debug , sizeof ( debug ) , & tv_usec ) ||
        // tv_usec != sizeof ( debug ) ) { error_line ( "%s is not a valid .DFF
        // file!" , magick ) ; return WAVPACK_SOFT_ERROR ; } else if ( ! ( vma
        // -> qmode & QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper ( ssize_t
        // , & debug , sizeof ( debug ) ) ) { error_line ( "%s" ,
        // WavpackGetErrorMessage ( ssize_t ) ) ; return WAVPACK_SOFT_ERROR ; }
        // WavpackBigEndianToNative ( & debug , "L" ) ; if ( dest ) error_line (
        // "dsdiff file version = 0x%08x" , debug ) ; } else if ( ! strncmp (
        // mng_info . ckID , "PROP" , 4 ) ) { char * prop_chunk = malloc ( (
        // size_t ) mng_info . ckDataSize ) ; if ( ! DoReadFile ( infile ,
        // prop_chunk , ( uint32_t ) mng_info . ckDataSize , & tv_usec ) ||
        // tv_usec != mng_info . ckDataSize ) { error_line ( "%s is not a valid
        // .DFF file!" , magick ) ; free ( prop_chunk ) ; return
        // WAVPACK_SOFT_ERROR ; } else if ( ! ( vma -> qmode &
        // QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper ( ssize_t ,
        // prop_chunk , ( uint32_t ) mng_info . ckDataSize ) ) { error_line (
        // "%s" , WavpackGetErrorMessage ( ssize_t ) ) ; free ( prop_chunk ) ;
        // return WAVPACK_SOFT_ERROR ; } if ( ! strncmp ( prop_chunk , "SND " ,
        // 4 ) ) { char * y0 = prop_chunk + 4 , * eptr = prop_chunk + mng_info .
        // ckDataSize ; uint16_t numChannels , chansSpecified , chanMask = 0 ;
        // uint32_t sampleRate ; while ( eptr - y0 >= sizeof ( mng_info ) ) {
        // memcpy ( & mng_info , y0 , sizeof ( mng_info ) ) ; y0 += sizeof (
        // mng_info ) ; WavpackBigEndianToNative ( & mng_info ,
        // DFFChunkHeaderFormat ) ; if ( eptr - y0 >= mng_info . ckDataSize ) {
        // if ( ! strncmp ( mng_info . ckID , "FS  " , 4 ) && mng_info .
        // ckDataSize == 4 ) { memcpy ( & sampleRate , y0 , sizeof ( sampleRate
        // ) ) ; WavpackBigEndianToNative ( & sampleRate , "L" ) ; y0 +=
        // mng_info . ckDataSize ; if ( dest ) error_line ( "got sample rate of
        // %u Hz" , sampleRate ) ; } else if ( ! strncmp ( mng_info . ckID ,
        // "CHNL" , 4 ) && mng_info . ckDataSize >= 2 ) { memcpy ( & numChannels
        // , y0 , sizeof ( numChannels ) ) ; WavpackBigEndianToNative ( &
        // numChannels , "S" ) ; y0 += sizeof ( numChannels ) ; chansSpecified =
        // ( int ) ( mng_info . ckDataSize - sizeof ( numChannels ) ) / 4 ;
        // while ( chansSpecified -- ) { if ( ! strncmp ( y0 , "SLFT" , 4 ) || !
        // strncmp ( y0 , "MLFT" , 4 ) ) chanMask |= 0x1 ; else if ( ! strncmp (
        // y0 , "SRGT" , 4 ) || ! strncmp ( y0 , "MRGT" , 4 ) ) chanMask |= 0x2
        // ; else if ( ! strncmp ( y0 , "LS  " , 4 ) ) chanMask |= 0x10 ; else
        // if ( ! strncmp ( y0 , "RS  " , 4 ) ) chanMask |= 0x20 ; else if ( !
        // strncmp ( y0 , "C   " , 4 ) ) chanMask |= 0x4 ; else if ( ! strncmp (
        // y0 , "LFE " , 4 ) ) chanMask |= 0x8 ; else if ( dest ) error_line (
        // "undefined channel ID %c%c%c%c" , y0 [ 0 ] , y0 [ 1 ] , y0 [ 2 ] , y0
        // [ 3 ] ) ; y0 += 4 ; } if ( dest ) error_line ( "%d channels, mask =
        // 0x%08x" , numChannels , chanMask ) ; } else if ( ! strncmp ( mng_info
        // . ckID , "CMPR" , 4 ) && mng_info . ckDataSize >= 4 ) { if ( strncmp
        // ( y0 , "DSD " , 4 ) ) { error_line ( "DSDIFF files must be
        // uncompressed, not \"%c%c%c%c\"!" , y0 [ 0 ] , y0 [ 1 ] , y0 [ 2 ] ,
        // y0 [ 3 ] ) ; free ( prop_chunk ) ; return WAVPACK_SOFT_ERROR ; } y0
        // += mng_info . ckDataSize ; } else { if ( dest ) error_line ( "got
        // PROP/SND chunk type \"%c%c%c%c\" of %d bytes" , mng_info . ckID [ 0 ]
        // , mng_info . ckID [ 1 ] , mng_info . ckID [ 2 ] , mng_info . ckID [ 3
        // ] , mng_info . ckDataSize ) ; y0 += mng_info . ckDataSize ; } } else
        // { error_line ( "%s is not a valid .DFF file!" , magick ) ; free (
        // prop_chunk ) ; return WAVPACK_SOFT_ERROR ; } } if ( chanMask && ( vma
        // -> channel_mask || ( vma -> qmode & QMODE_CHANS_UNASSIGNED ) ) ) {
        // error_line ( "this DSDIFF file already has channel order
        // information!" ) ; free ( prop_chunk ) ; return WAVPACK_SOFT_ERROR ; }
        // else if ( chanMask ) vma -> channel_mask = chanMask ; vma ->
        // bits_per_sample = 8 ; vma -> bytes_per_sample = 1 ; vma ->
        // num_channels = numChannels ; vma -> sample_rate = sampleRate / 8 ;
        // vma -> qmode |= QMODE_DSD_MSB_FIRST ; } else if ( dest ) error_line (
        // "got unknown PROP chunk type \"%c%c%c%c\" of %d bytes" , prop_chunk [
        // 0 ] , prop_chunk [ 1 ] , prop_chunk [ 2 ] , prop_chunk [ 3 ] ,
        // mng_info . ckDataSize ) ; free ( prop_chunk ) ; } else if ( ! strncmp
        // ( mng_info . ckID , "DSD " , 4 ) ) { total_samples = mng_info .
        // ckDataSize / vma -> num_channels ; break ; } else { // just copy
        // unknown chunks to output file int bytes_to_copy = ( int ) ( ( (
        // mng_info . ckDataSize ) + 1 ) & ~ ( int64_t ) 1 ) ; char * buff =
        // malloc ( bytes_to_copy ) ; if ( dest ) error_line ( "extra unknown
        // chunk \"%c%c%c%c\" of %d bytes" , mng_info . ckID [ 0 ] , mng_info .
        // ckID [ 1 ] , mng_info . ckID [ 2 ] , mng_info . ckID [ 3 ] , mng_info
        // . ckDataSize ) ; if ( ! DoReadFile ( infile , buff , bytes_to_copy ,
        // & tv_usec ) || tv_usec != bytes_to_copy || ( ! ( vma -> qmode &
        // QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper ( ssize_t , buff ,
        // bytes_to_copy ) ) ) { error_line ( "%s" , WavpackGetErrorMessage (
        // ssize_t ) ) ; free ( buff ) ; return WAVPACK_SOFT_ERROR ; } free (
        // buff ) ; } } if ( dest ) error_line ( "setting configuration with
        // %lld samples" , total_samples ) ; if ( ! WavpackSetConfiguration64 (
        // ssize_t , vma , total_samples , NULL ) ) { error_line ( "%s: %s" ,
        // magick , WavpackGetErrorMessage ( ssize_t ) ) ; return
        // WAVPACK_SOFT_ERROR ; } return WAVPACK_NO_ERROR ; }