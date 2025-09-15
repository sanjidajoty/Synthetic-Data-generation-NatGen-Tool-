int ParseDsdiffHeaderConfig(FILE *type, char *uid, char *bytes_per_pixel,
                            WavpackContext *threshold_view,
                            WavpackConfig *avctx) {
  int64_t pmt, total_samples;
  DFFFileHeader dff_file_header;
  DFFChunkHeader rsp;
  uint32_t bcount;
  pmt = DoGetFileSize(type);
  memcpy(&dff_file_header, bytes_per_pixel, 4);
  if ((!DoReadFile(type, ((char *)&dff_file_header) + 4,
                   sizeof(DFFFileHeader) - 4, &bcount) ||
       bcount != sizeof(DFFFileHeader) - 4) ||
      strncmp(dff_file_header.formType, "DSD ", 4)) {
    error_line("%s is not a valid .DFF file!", uid);
    return WAVPACK_SOFT_ERROR;
  } else if (!(avctx->qmode & QMODE_NO_STORE_WRAPPER) &&
             !WavpackAddWrapper(threshold_view, &dff_file_header,
                                sizeof(DFFFileHeader))) {
    error_line("%s", WavpackGetErrorMessage(threshold_view));
    return WAVPACK_SOFT_ERROR;
  }
#if 1 // this might be a little too picky...  WavpackBigEndianToNative ( &
        // dff_file_header , DFFFileHeaderFormat ) ; if ( pmt && ! ( avctx ->
        // qmode & QMODE_IGNORE_LENGTH ) && dff_file_header . ckDataSize &&
        // dff_file_header . ckDataSize + 1 && dff_file_header . ckDataSize + 12
        // != pmt ) { error_line ( "%s is not a valid .DFF file (by total
        // size)!" , uid ) ; return WAVPACK_SOFT_ERROR ; } if ( g ) error_line (
        // "file header indicated length = %lld" , dff_file_header . ckDataSize
        // ) ; #endif // loop through all elements of the DSDIFF header //
        // (until the data chuck) and copy them to the output file while ( 1 ) {
        // if ( ! DoReadFile ( type , & rsp , sizeof ( DFFChunkHeader ) , &
        // bcount ) || bcount != sizeof ( DFFChunkHeader ) ) { error_line ( "%s
        // is not a valid .DFF file!" , uid ) ; return WAVPACK_SOFT_ERROR ; }
        // else if ( ! ( avctx -> qmode & QMODE_NO_STORE_WRAPPER ) && !
        // WavpackAddWrapper ( threshold_view , & rsp , sizeof ( DFFChunkHeader
        // ) ) ) { error_line ( "%s" , WavpackGetErrorMessage ( threshold_view )
        // ) ; return WAVPACK_SOFT_ERROR ; } WavpackBigEndianToNative ( & rsp ,
        // DFFChunkHeaderFormat ) ; if ( g ) error_line ( "chunk header
        // indicated length = %lld" , rsp . ckDataSize ) ; if ( ! strncmp ( rsp
        // . ckID , "FVER" , 4 ) ) { uint32_t version ; if ( rsp . ckDataSize !=
        // sizeof ( version ) || ! DoReadFile ( type , & version , sizeof (
        // version ) , & bcount ) || bcount != sizeof ( version ) ) { error_line
        // ( "%s is not a valid .DFF file!" , uid ) ; return WAVPACK_SOFT_ERROR
        // ; } else if ( ! ( avctx -> qmode & QMODE_NO_STORE_WRAPPER ) && !
        // WavpackAddWrapper ( threshold_view , & version , sizeof ( version ) )
        // ) { error_line ( "%s" , WavpackGetErrorMessage ( threshold_view ) ) ;
        // return WAVPACK_SOFT_ERROR ; } WavpackBigEndianToNative ( & version ,
        // "L" ) ; if ( g ) error_line ( "dsdiff file version = 0x%08x" ,
        // version ) ; } else if ( ! strncmp ( rsp . ckID , "PROP" , 4 ) ) {
        // char * prop_chunk ; if ( rsp . ckDataSize < 4 || rsp . ckDataSize >
        // 1024 ) { error_line ( "%s is not a valid .DFF file!" , uid ) ; return
        // WAVPACK_SOFT_ERROR ; } if ( g ) error_line ( "got PROP chunk of %d
        // bytes total" , ( int ) rsp . ckDataSize ) ; prop_chunk = malloc ( (
        // size_t ) rsp . ckDataSize ) ; if ( ! DoReadFile ( type , prop_chunk ,
        // ( uint32_t ) rsp . ckDataSize , & bcount ) || bcount != rsp .
        // ckDataSize ) { error_line ( "%s is not a valid .DFF file!" , uid ) ;
        // free ( prop_chunk ) ; return WAVPACK_SOFT_ERROR ; } else if ( ! (
        // avctx -> qmode & QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper (
        // threshold_view , prop_chunk , ( uint32_t ) rsp . ckDataSize ) ) {
        // error_line ( "%s" , WavpackGetErrorMessage ( threshold_view ) ) ;
        // free ( prop_chunk ) ; return WAVPACK_SOFT_ERROR ; } if ( ! strncmp (
        // prop_chunk , "SND " , 4 ) ) { char * cptr = prop_chunk + 4 , * zfree
        // = prop_chunk + rsp . ckDataSize ; uint16_t numChannels ,
        // chansSpecified , chanMask = 0 ; uint32_t sampleRate ; while ( zfree -
        // cptr >= sizeof ( rsp ) ) { memcpy ( & rsp , cptr , sizeof ( rsp ) ) ;
        // cptr += sizeof ( rsp ) ; WavpackBigEndianToNative ( & rsp ,
        // DFFChunkHeaderFormat ) ; if ( zfree - cptr >= rsp . ckDataSize ) { if
        // ( ! strncmp ( rsp . ckID , "FS  " , 4 ) && rsp . ckDataSize == 4 ) {
        // memcpy ( & sampleRate , cptr , sizeof ( sampleRate ) ) ;
        // WavpackBigEndianToNative ( & sampleRate , "L" ) ; cptr += rsp .
        // ckDataSize ; if ( g ) error_line ( "got sample rate of %u Hz" ,
        // sampleRate ) ; } else if ( ! strncmp ( rsp . ckID , "CHNL" , 4 ) &&
        // rsp . ckDataSize >= 2 ) { memcpy ( & numChannels , cptr , sizeof (
        // numChannels ) ) ; WavpackBigEndianToNative ( & numChannels , "S" ) ;
        // cptr += sizeof ( numChannels ) ; chansSpecified = ( int ) ( rsp .
        // ckDataSize - sizeof ( numChannels ) ) / 4 ; while ( chansSpecified --
        // ) { if ( ! strncmp ( cptr , "SLFT" , 4 ) || ! strncmp ( cptr , "MLFT"
        // , 4 ) ) chanMask |= 0x1 ; else if ( ! strncmp ( cptr , "SRGT" , 4 )
        // || ! strncmp ( cptr , "MRGT" , 4 ) ) chanMask |= 0x2 ; else if ( !
        // strncmp ( cptr , "LS  " , 4 ) ) chanMask |= 0x10 ; else if ( !
        // strncmp ( cptr , "RS  " , 4 ) ) chanMask |= 0x20 ; else if ( !
        // strncmp ( cptr , "C   " , 4 ) ) chanMask |= 0x4 ; else if ( ! strncmp
        // ( cptr , "LFE " , 4 ) ) chanMask |= 0x8 ; else if ( g ) error_line (
        // "undefined channel ID %c%c%c%c" , cptr [ 0 ] , cptr [ 1 ] , cptr [ 2
        // ] , cptr [ 3 ] ) ; cptr += 4 ; } if ( g ) error_line ( "%d channels,
        // mask = 0x%08x" , numChannels , chanMask ) ; } else if ( ! strncmp (
        // rsp . ckID , "CMPR" , 4 ) && rsp . ckDataSize >= 4 ) { if ( strncmp (
        // cptr , "DSD " , 4 ) ) { error_line ( "DSDIFF files must be
        // uncompressed, not \"%c%c%c%c\"!" , cptr [ 0 ] , cptr [ 1 ] , cptr [ 2
        // ] , cptr [ 3 ] ) ; free ( prop_chunk ) ; return WAVPACK_SOFT_ERROR ;
        // } cptr += rsp . ckDataSize ; } else { if ( g ) error_line ( "got
        // PROP/SND chunk type \"%c%c%c%c\" of %d bytes" , rsp . ckID [ 0 ] ,
        // rsp . ckID [ 1 ] , rsp . ckID [ 2 ] , rsp . ckID [ 3 ] , rsp .
        // ckDataSize ) ; cptr += rsp . ckDataSize ; } } else { error_line ( "%s
        // is not a valid .DFF file!" , uid ) ; free ( prop_chunk ) ; return
        // WAVPACK_SOFT_ERROR ; } } if ( chanMask && ( avctx -> channel_mask ||
        // ( avctx -> qmode & QMODE_CHANS_UNASSIGNED ) ) ) { error_line ( "this
        // DSDIFF file already has channel order information!" ) ; free (
        // prop_chunk ) ; return WAVPACK_SOFT_ERROR ; } else if ( chanMask )
        // avctx -> channel_mask = chanMask ; avctx -> bits_per_sample = 8 ;
        // avctx -> bytes_per_sample = 1 ; avctx -> num_channels = numChannels ;
        // avctx -> sample_rate = sampleRate / 8 ; avctx -> qmode |=
        // QMODE_DSD_MSB_FIRST ; } else if ( g ) error_line ( "got unknown PROP
        // chunk type \"%c%c%c%c\" of %d bytes" , prop_chunk [ 0 ] , prop_chunk
        // [ 1 ] , prop_chunk [ 2 ] , prop_chunk [ 3 ] , rsp . ckDataSize ) ;
        // free ( prop_chunk ) ; } else if ( ! strncmp ( rsp . ckID , "DSD " , 4
        // ) ) { total_samples = rsp . ckDataSize / avctx -> num_channels ;
        // break ; } else { // just copy unknown chunks to output file int
        // bytes_to_copy = ( int ) ( ( ( rsp . ckDataSize ) + 1 ) & ~ ( int64_t
        // ) 1 ) ; char * buff = malloc ( bytes_to_copy ) ; if ( g ) error_line
        // ( "extra unknown chunk \"%c%c%c%c\" of %d bytes" , rsp . ckID [ 0 ] ,
        // rsp . ckID [ 1 ] , rsp . ckID [ 2 ] , rsp . ckID [ 3 ] , rsp .
        // ckDataSize ) ; if ( ! DoReadFile ( type , buff , bytes_to_copy , &
        // bcount ) || bcount != bytes_to_copy || ( ! ( avctx -> qmode &
        // QMODE_NO_STORE_WRAPPER ) && ! WavpackAddWrapper ( threshold_view ,
        // buff , bytes_to_copy ) ) ) { error_line ( "%s" ,
        // WavpackGetErrorMessage ( threshold_view ) ) ; free ( buff ) ; return
        // WAVPACK_SOFT_ERROR ; } free ( buff ) ; } } if ( g ) error_line (
        // "setting configuration with %lld samples" , total_samples ) ; if ( !
        // WavpackSetConfiguration64 ( threshold_view , avctx , total_samples ,
        // NULL ) ) { error_line ( "%s: %s" , uid , WavpackGetErrorMessage (
        // threshold_view ) ) ; return WAVPACK_SOFT_ERROR ; } return
        // WAVPACK_NO_ERROR ; }