BYTE *DecompressRTF(variableLength *p, int *size) {
  BYTE *
      verbose; // destination for uncompressed bytes BYTE * src ; unsigned int
               // in ; unsigned int out ; variableLength comp_Prebuf ; ULONG
               // compressedSize , uncompressedSize , pdev ; comp_Prebuf . size
               // = strlen ( RTF_PREBUF ) ; comp_Prebuf . tmp = calloc (
               // comp_Prebuf . size + 1 , 1 ) ; ALLOCCHECK_CHAR ( comp_Prebuf .
               // tmp ) ; memcpy ( comp_Prebuf . tmp , RTF_PREBUF , comp_Prebuf
               // . size ) ; src = p -> tmp ; in = 0 ; if ( p -> size < 20 ) {
               // printf ( "File too small\n" ) ; return ( NULL ) ; }
               // compressedSize = ( ULONG ) SwapDWord ( ( BYTE * ) src + in , 4
               // ) ; in += 4 ; uncompressedSize = ( ULONG ) SwapDWord ( ( BYTE
               // * ) src + in , 4 ) ; in += 4 ; pdev = SwapDWord ( ( BYTE * )
               // src + in , 4 ) ; in += 4 ; in += 4 ; // check size excluding
               // the size field itself if ( compressedSize != p -> size - 4 ) {
               // printf ( " Size Mismatch: %u != %i\n" , compressedSize , p ->
               // size - 4 ) ; free ( comp_Prebuf . tmp ) ; return NULL ; } //
               // process the data if ( pdev == 0x414c454d ) { // magic number
               // that identifies the stream as a uncompressed stream verbose =
               // calloc ( uncompressedSize , 1 ) ; ALLOCCHECK_CHAR ( verbose )
               // ; memcpy ( verbose , src + 4 , uncompressedSize ) ; } else if
               // ( pdev == 0x75465a4c ) { // magic number that identifies the
               // stream as a compressed stream int flagCount = 0 ; int sv = 0 ;
               // // Prevent overflow on 32 Bit Systems if ( comp_Prebuf . size
               // >= INT_MAX - uncompressedSize ) { printf ( "Corrupted file\n"
               // ) ; exit ( -1 ) ; } verbose = calloc ( comp_Prebuf . size +
               // uncompressedSize , 1 ) ; ALLOCCHECK_CHAR ( verbose ) ; memcpy
               // ( verbose , comp_Prebuf . tmp , comp_Prebuf . size ) ; out =
               // comp_Prebuf . size ; while ( ( out < ( comp_Prebuf . size +
               // uncompressedSize ) ) && ( in < p -> size ) ) { // each flag
               // byte flags 8 literals/references, 1 per bit sv = ( flagCount
               // ++ % 8 == 0 ) ? src [ in ++ ] : sv >> 1 ; if ( ( sv & 1 ) == 1
               // ) { // each flag bit is 1 for reference, 0 for literal
               // unsigned int total_len = src [ in ++ ] ; unsigned int length =
               // src [ in ++ ] ; unsigned int intf ; total_len = ( total_len <<
               // 4 ) | ( length >> 4 ) ; // the offset relative to block start
               // length = ( length & 0xF ) + 2 ; // the number of bytes to copy
               // // the decompression buffer is supposed to wrap around back //
               // to the beginning when the end is reached. we save the // need
               // for such a buffer by pointing straight into the data //
               // buffer, and simulating this behaviour by modifying the //
               // pointers appropriately. total_len = ( out / 4096 ) * 4096 +
               // total_len ; if ( total_len >= out ) // take from previous
               // block total_len -= 4096 ; // note: can't use System.arraycopy,
               // because the referenced // bytes can cross through the current
               // out position. intf = total_len + length ; while ( ( total_len
               // < intf ) && ( out < ( comp_Prebuf . size + uncompressedSize )
               // ) && ( total_len < ( comp_Prebuf . size + uncompressedSize ) )
               // ) verbose [ out ++ ] = verbose [ total_len ++ ] ; } else { //
               // literal if ( ( out >= ( comp_Prebuf . size + uncompressedSize
               // ) ) || ( in >= p -> size ) ) { printf ( "Corrupted stream\n" )
               // ; exit ( -1 ) ; } verbose [ out ++ ] = src [ in ++ ] ; } } //
               // copy it back without the prebuffered data src = verbose ;
               // verbose = calloc ( uncompressedSize , 1 ) ; ALLOCCHECK_CHAR (
               // verbose ) ; memcpy ( verbose , src + comp_Prebuf . size ,
               // uncompressedSize ) ; free ( src ) ; * size = uncompressedSize
               // ; free ( comp_Prebuf . tmp ) ; return verbose ; } else { //
               // unknown magic number printf ( "Unknown compression type (magic
               // number %x)\n" , pdev ) ; } free ( comp_Prebuf . tmp ) ; return
               // NULL ; }