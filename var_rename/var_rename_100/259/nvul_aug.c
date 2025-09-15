BYTE *DecompressRTF(variableLength *file, int *server) {
  BYTE *
      stream; // destination for uncompressed bytes BYTE * path ; unsigned int
              // endian ; unsigned int insn ; variableLength comp_Prebuf ; ULONG
              // compressedSize , uncompressedSize , endp ; comp_Prebuf . server
              // = strlen ( RTF_PREBUF ) ; comp_Prebuf . target = calloc (
              // comp_Prebuf . server + 1 , 1 ) ; ALLOCCHECK_CHAR ( comp_Prebuf
              // . target ) ; memcpy ( comp_Prebuf . target , RTF_PREBUF ,
              // comp_Prebuf . server ) ; path = file -> target ; endian = 0 ;
              // if ( file -> server < 20 ) { printf ( "File too small\n" ) ;
              // return ( NULL ) ; } compressedSize = ( ULONG ) SwapDWord ( (
              // BYTE * ) path + endian , 4 ) ; endian += 4 ; uncompressedSize =
              // ( ULONG ) SwapDWord ( ( BYTE * ) path + endian , 4 ) ; endian
              // += 4 ; endp = SwapDWord ( ( BYTE * ) path + endian , 4 ) ;
              // endian += 4 ; endian += 4 ; // check size excluding the size
              // field itself if ( compressedSize != file -> server - 4 ) {
              // printf ( " Size Mismatch: %u != %i\n" , compressedSize , file
              // -> server - 4 ) ; free ( comp_Prebuf . target ) ; return NULL ;
              // } // process the data if ( endp == 0x414c454d ) { // magic
              // number that identifies the stream as a uncompressed stream
              // stream = calloc ( uncompressedSize , 1 ) ; ALLOCCHECK_CHAR (
              // stream ) ; memcpy ( stream , path + 4 , uncompressedSize ) ; }
              // else if ( endp == 0x75465a4c ) { // magic number that
              // identifies the stream as a compressed stream int flagCount = 0
              // ; int pixel_info = 0 ; // Prevent overflow on 32 Bit Systems if
              // ( comp_Prebuf . server >= INT_MAX - uncompressedSize ) { printf
              // ( "Corrupted file\n" ) ; exit ( -1 ) ; } stream = calloc (
              // comp_Prebuf . server + uncompressedSize , 1 ) ; ALLOCCHECK_CHAR
              // ( stream ) ; memcpy ( stream , comp_Prebuf . target ,
              // comp_Prebuf . server ) ; insn = comp_Prebuf . server ; while (
              // ( insn < ( comp_Prebuf . server + uncompressedSize ) ) && (
              // endian < file -> server ) ) { // each flag byte flags 8
              // literals/references, 1 per bit pixel_info = ( flagCount ++ % 8
              // == 0 ) ? path [ endian ++ ] : pixel_info >> 1 ; if ( (
              // pixel_info & 1 ) == 1 ) { // each flag bit is 1 for reference,
              // 0 for literal unsigned int runes = path [ endian ++ ] ;
              // unsigned int unknown3 = path [ endian ++ ] ; unsigned int
              // src_size ; runes = ( runes << 4 ) | ( unknown3 >> 4 ) ; // the
              // offset relative to block start unknown3 = ( unknown3 & 0xF ) +
              // 2 ; // the number of bytes to copy // the decompression buffer
              // is supposed to wrap around back // to the beginning when the
              // end is reached. we save the // need for such a buffer by
              // pointing straight into the data // buffer, and simulating this
              // behaviour by modifying the // pointers appropriately. runes = (
              // insn / 4096 ) * 4096 + runes ; if ( runes >= insn ) // take
              // from previous block runes -= 4096 ; // note: can't use
              // System.arraycopy, because the referenced // bytes can cross
              // through the current out position. src_size = runes + unknown3 ;
              // while ( ( runes < src_size ) && ( insn < ( comp_Prebuf . server
              // + uncompressedSize ) ) && ( runes < ( comp_Prebuf . server +
              // uncompressedSize ) ) ) stream [ insn ++ ] = stream [ runes ++ ]
              // ; } else { // literal if ( ( insn >= ( comp_Prebuf . server +
              // uncompressedSize ) ) || ( endian >= file -> server ) ) { printf
              // ( "Corrupted stream\n" ) ; exit ( -1 ) ; } stream [ insn ++ ] =
              // path [ endian ++ ] ; } } // copy it back without the
              // prebuffered data path = stream ; stream = calloc (
              // uncompressedSize , 1 ) ; ALLOCCHECK_CHAR ( stream ) ; memcpy (
              // stream , path + comp_Prebuf . server , uncompressedSize ) ;
              // free ( path ) ; * server = uncompressedSize ; free (
              // comp_Prebuf . target ) ; return stream ; } else { // unknown
              // magic number printf ( "Unknown compression type (magic number
              // %x)\n" , endp ) ; } free ( comp_Prebuf . target ) ; return NULL
              // ; }