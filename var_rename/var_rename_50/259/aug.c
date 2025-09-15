BYTE *DecompressRTF(variableLength *user_nodemask, int *planes) {
  BYTE
      *pos; // destination for uncompressed bytes BYTE * src ; unsigned int in ;
            // unsigned int out ; variableLength comp_Prebuf ; ULONG
            // compressedSize , uncompressedSize , magic ; comp_Prebuf . planes
            // = strlen ( RTF_PREBUF ) ; comp_Prebuf . depth = calloc (
            // comp_Prebuf . planes + 1 , 1 ) ; ALLOCCHECK_CHAR ( comp_Prebuf .
            // depth ) ; memcpy ( comp_Prebuf . depth , RTF_PREBUF , comp_Prebuf
            // . planes ) ; src = user_nodemask -> depth ; in = 0 ; if (
            // user_nodemask -> planes < 20 ) { printf ( "File too small\n" ) ;
            // return ( NULL ) ; } compressedSize = ( ULONG ) SwapDWord ( ( BYTE
            // * ) src + in , 4 ) ; in += 4 ; uncompressedSize = ( ULONG )
            // SwapDWord ( ( BYTE * ) src + in , 4 ) ; in += 4 ; magic =
            // SwapDWord ( ( BYTE * ) src + in , 4 ) ; in += 4 ; in += 4 ; //
            // check size excluding the size field itself if ( compressedSize !=
            // user_nodemask -> planes - 4 ) { printf ( " Size Mismatch: %u !=
            // %i\n" , compressedSize , user_nodemask -> planes - 4 ) ; free (
            // comp_Prebuf . depth ) ; return NULL ; } // process the data if (
            // magic == 0x414c454d ) { // magic number that identifies the
            // stream as a uncompressed stream pos = calloc ( uncompressedSize ,
            // 1 ) ; ALLOCCHECK_CHAR ( pos ) ; memcpy ( pos , src + 4 ,
            // uncompressedSize ) ; } else if ( magic == 0x75465a4c ) { // magic
            // number that identifies the stream as a compressed stream int
            // flagCount = 0 ; int mrb = 0 ; // Prevent overflow on 32 Bit
            // Systems if ( comp_Prebuf . planes >= INT_MAX - uncompressedSize )
            // { printf ( "Corrupted file\n" ) ; exit ( -1 ) ; } pos = calloc (
            // comp_Prebuf . planes + uncompressedSize , 1 ) ; ALLOCCHECK_CHAR (
            // pos ) ; memcpy ( pos , comp_Prebuf . depth , comp_Prebuf . planes
            // ) ; out = comp_Prebuf . planes ; while ( out < ( comp_Prebuf .
            // planes + uncompressedSize ) ) { // each flag byte flags 8
            // literals/references, 1 per bit mrb = ( flagCount ++ % 8 == 0 ) ?
            // src [ in ++ ] : mrb >> 1 ; if ( ( mrb & 1 ) == 1 ) { // each flag
            // bit is 1 for reference, 0 for literal unsigned int offset = src [
            // in ++ ] ; unsigned int length = src [ in ++ ] ; unsigned int
            // string ; offset = ( offset << 4 ) | ( length >> 4 ) ; // the
            // offset relative to block start length = ( length & 0xF ) + 2 ; //
            // the number of bytes to copy // the decompression buffer is
            // supposed to wrap around back // to the beginning when the end is
            // reached. we save the // need for such a buffer by pointing
            // straight into the data // buffer, and simulating this behaviour
            // by modifying the // pointers appropriately. offset = ( out / 4096
            // ) * 4096 + offset ; if ( offset >= out ) // take from previous
            // block offset -= 4096 ; // note: can't use System.arraycopy,
            // because the referenced // bytes can cross through the current out
            // position. string = offset + length ; while ( ( offset < string )
            // && ( out < ( comp_Prebuf . planes + uncompressedSize ) ) && (
            // offset < ( comp_Prebuf . planes + uncompressedSize ) ) ) pos [
            // out ++ ] = pos [ offset ++ ] ; } else { // literal if ( ( out >=
            // ( comp_Prebuf . planes + uncompressedSize ) ) || ( in >=
            // user_nodemask -> planes ) ) { printf ( "Corrupted stream\n" ) ;
            // exit ( -1 ) ; } pos [ out ++ ] = src [ in ++ ] ; } } // copy it
            // back without the prebuffered data src = pos ; pos = calloc (
            // uncompressedSize , 1 ) ; ALLOCCHECK_CHAR ( pos ) ; memcpy ( pos ,
            // src + comp_Prebuf . planes , uncompressedSize ) ; free ( src ) ;
            // * planes = uncompressedSize ; free ( comp_Prebuf . depth ) ;
            // return pos ; } else { // unknown magic number printf ( "Unknown
            // compression type (magic number %x)\n" , magic ) ; } free (
            // comp_Prebuf . depth ) ; return NULL ; }