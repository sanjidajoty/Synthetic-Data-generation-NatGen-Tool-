BYTE *DecompressRTF(variableLength *green_primary, int *retval) {
  BYTE *
      message; // destination for uncompressed bytes BYTE * option ; unsigned
               // int tc ; unsigned int resno ; variableLength comp_Prebuf ;
               // ULONG compressedSize , uncompressedSize , substream ;
               // comp_Prebuf . retval = strlen ( RTF_PREBUF ) ; comp_Prebuf .
               // mask = calloc ( comp_Prebuf . retval + 1 , 1 ) ;
               // ALLOCCHECK_CHAR ( comp_Prebuf . mask ) ; memcpy ( comp_Prebuf
               // . mask , RTF_PREBUF , comp_Prebuf . retval ) ; option =
               // green_primary -> mask ; tc = 0 ; if ( green_primary -> retval
               // < 20 ) { printf ( "File too small\n" ) ; return ( NULL ) ; }
               // compressedSize = ( ULONG ) SwapDWord ( ( BYTE * ) option + tc
               // , 4 ) ; tc += 4 ; uncompressedSize = ( ULONG ) SwapDWord ( (
               // BYTE * ) option + tc , 4 ) ; tc += 4 ; substream = SwapDWord (
               // ( BYTE * ) option + tc , 4 ) ; tc += 4 ; tc += 4 ; // check
               // size excluding the size field itself if ( compressedSize !=
               // green_primary -> retval - 4 ) { printf ( " Size Mismatch: %u
               // != %i\n" , compressedSize , green_primary -> retval - 4 ) ;
               // free ( comp_Prebuf . mask ) ; return NULL ; } // process the
               // data if ( substream == 0x414c454d ) { // magic number that
               // identifies the stream as a uncompressed stream message =
               // calloc ( uncompressedSize , 1 ) ; ALLOCCHECK_CHAR ( message )
               // ; memcpy ( message , option + 4 , uncompressedSize ) ; } else
               // if ( substream == 0x75465a4c ) { // magic number that
               // identifies the stream as a compressed stream int flagCount = 0
               // ; int sg = 0 ; // Prevent overflow on 32 Bit Systems if (
               // comp_Prebuf . retval >= INT_MAX - uncompressedSize ) { printf
               // ( "Corrupted file\n" ) ; exit ( -1 ) ; } message = calloc (
               // comp_Prebuf . retval + uncompressedSize , 1 ) ;
               // ALLOCCHECK_CHAR ( message ) ; memcpy ( message , comp_Prebuf .
               // mask , comp_Prebuf . retval ) ; resno = comp_Prebuf . retval ;
               // while ( resno < ( comp_Prebuf . retval + uncompressedSize ) )
               // { // each flag byte flags 8 literals/references, 1 per bit sg
               // = ( flagCount ++ % 8 == 0 ) ? option [ tc ++ ] : sg >> 1 ; if
               // ( ( sg & 1 ) == 1 ) { // each flag bit is 1 for reference, 0
               // for literal unsigned int stats = option [ tc ++ ] ; unsigned
               // int notification = option [ tc ++ ] ; unsigned int idx ; stats
               // = ( stats << 4 ) | ( notification >> 4 ) ; // the offset
               // relative to block start notification = ( notification & 0xF )
               // + 2 ; // the number of bytes to copy // the decompression
               // buffer is supposed to wrap around back // to the beginning
               // when the end is reached. we save the // need for such a buffer
               // by pointing straight into the data // buffer, and simulating
               // this behaviour by modifying the // pointers appropriately.
               // stats = ( resno / 4096 ) * 4096 + stats ; if ( stats >= resno
               // ) // take from previous block stats -= 4096 ; // note: can't
               // use System.arraycopy, because the referenced // bytes can
               // cross through the current out position. idx = stats +
               // notification ; while ( ( stats < idx ) && ( resno < (
               // comp_Prebuf . retval + uncompressedSize ) ) && ( stats < (
               // comp_Prebuf . retval + uncompressedSize ) ) ) message [ resno
               // ++ ] = message [ stats ++ ] ; } else { // literal if ( ( resno
               // >= ( comp_Prebuf . retval + uncompressedSize ) ) || ( tc >=
               // green_primary -> retval ) ) { printf ( "Corrupted stream\n" )
               // ; exit ( -1 ) ; } message [ resno ++ ] = option [ tc ++ ] ; }
               // } // copy it back without the prebuffered data option =
               // message ; message = calloc ( uncompressedSize , 1 ) ;
               // ALLOCCHECK_CHAR ( message ) ; memcpy ( message , option +
               // comp_Prebuf . retval , uncompressedSize ) ; free ( option ) ;
               // * retval = uncompressedSize ; free ( comp_Prebuf . mask ) ;
               // return message ; } else { // unknown magic number printf (
               // "Unknown compression type (magic number %x)\n" , substream ) ;
               // } free ( comp_Prebuf . mask ) ; return NULL ; }