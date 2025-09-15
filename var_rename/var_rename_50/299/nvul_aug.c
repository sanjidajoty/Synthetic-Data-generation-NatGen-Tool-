MultiPartInputFile : : Data
    : : chunkOffsetReconstruction(
            OPENEXR_IMF_INTERNAL_NAMESPACE
            :
            : IStream &sections,
              const temp<InputPartData *> &
                  rec) { // // Reconstruct broken chunk offset tables. Stop once
                         // we received any exception. // Int64 pi = sections .
                         // tellg ( ) ; // // check we understand all the parts
                         // available: if not, we cannot continue // exceptions
                         // thrown here should trickle back up to the
                         // constructor // for ( size_t i = 0 ; i < rec . size (
                         // ) ; i ++ ) { Header & z = rec [ i ] -> z ; // // do
                         // we have a valid type entry? // we only need them for
                         // true multipart files or single part non-image (deep)
                         // files // if ( ! z . hasType ( ) && ( isMultiPart (
                         // version ) || isNonImage ( version ) ) ) { throw
                         // IEX_NAMESPACE : : ArgExc ( "cannot reconstruct
                         // incomplete file: part with missing type" ) ; } if (
                         // ! isSupportedType ( z . type ( ) ) ) { throw
                         // IEX_NAMESPACE : : ArgExc ( "cannot reconstruct
                         // incomplete file: part with unknown type " + z . type
                         // ( ) ) ; } } // how many chunks should we read? We
                         // should stop when we reach the end size_t traits = 0
                         // ; // for tiled-based parts, array of (pointers to)
                         // tileOffsets objects // to create mapping between
                         // tile coordinates and chunk table indices temp <
                         // TileOffsets * > tileOffsets ( rec . size ( ) ) ; //
                         // for scanline-based parts, number of scanlines in
                         // each chunk temp < int > rowsizes ( rec . size ( ) )
                         // ; for ( size_t i = 0 ; i < rec . size ( ) ; i ++ ) {
                         // traits += rec [ i ] -> chunkOffsets . size ( ) ; if
                         // ( isTiled ( rec [ i ] -> z . type ( ) ) ) {
                         // tileOffsets [ i ] = createTileOffsets ( rec [ i ] ->
                         // z ) ; } else { tileOffsets [ i ] = NULL ; // (TODO)
                         // fix this so that it doesn't need to be revised for
                         // future compression types. switch ( rec [ i ] -> z .
                         // compression ( ) ) { case DWAB_COMPRESSION : rowsizes
                         // [ i ] = 256 ; break ; case PIZ_COMPRESSION : case
                         // B44_COMPRESSION : case B44A_COMPRESSION : case
                         // DWAA_COMPRESSION : rowsizes [ i ] = 32 ; break ;
                         // case ZIP_COMPRESSION : case PXR24_COMPRESSION :
                         // rowsizes [ i ] = 16 ; break ; case ZIPS_COMPRESSION
                         // : case RLE_COMPRESSION : case NO_COMPRESSION :
                         // rowsizes [ i ] = 1 ; break ; default : throw (
                         // IEX_NAMESPACE : : ArgExc ( "Unknown compression
                         // method in chunk offset reconstruction" ) ) ; } } }
                         // try  { // //  // Int64 chunk_start = pi ; for (
                         // size_t i = 0 ; i < traits ; i ++ ) { // // do we
                         // have a part number? // int partNumber = 0 ; if (
                         // isMultiPart ( version ) ) {
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                         // sections , partNumber ) ; } if ( partNumber < 0 ||
                         // partNumber >= static_cast < int > ( rec . size ( ) )
                         // ) { throw IEX_NAMESPACE : : IoExc ( "part number out
                         // of range" ) ; } Header & z = rec [ partNumber ] -> z
                         // ; // size of chunk NOT including multipart field
                         // Int64 option = 0 ; if ( isTiled ( z . type ( ) ) ) {
                         // // //  // int tilex , tiley , levelx , levely ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                         // sections , tilex ) ; OPENEXR_IMF_INTERNAL_NAMESPACE
                         // : : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE :
                         // : StreamIO > ( sections , tiley ) ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                         // sections , levelx ) ; OPENEXR_IMF_INTERNAL_NAMESPACE
                         // : : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE :
                         // : StreamIO > ( sections , levely ) ; //std::cout <<
                         // "chunk_start for " << tilex <<',' << tiley << ',' <<
                         // levelx << ' ' << levely << ':' << chunk_start <<
                         // std::endl; if ( ! tileOffsets [ partNumber ] ) { //
                         // this shouldn't actually happen - we should have
                         // allocated a valid // tileOffsets for any part which
                         // isTiled throw IEX_NAMESPACE : : IoExc ( "part not
                         // tiled" ) ; } if ( ! tileOffsets [ partNumber ] ->
                         // isValidTile ( tilex , tiley , levelx , levely ) ) {
                         // throw IEX_NAMESPACE : : IoExc ( "invalid tile
                         // coordinates" ) ; } ( * tileOffsets [ partNumber ] )
                         // ( tilex , tiley , levelx , levely ) = chunk_start ;
                         // // compute chunk sizes - different procedure for
                         // deep tiles and regular // ones if ( z . type ( ) ==
                         // DEEPTILE ) { Int64 x0 ; Int64 bits_per_pixel ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                         // sections , x0 ) ; OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // StreamIO > ( sections , bits_per_pixel ) ; //add 40
                         // byte header to packed sizes (tile coordinates,
                         // packed sizes, unpacked size) option = x0 +
                         // bits_per_pixel + 40 ; } else { // regular image has
                         // 20 bytes of header, 4 byte chunksize; int shdr ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                         // sections , shdr ) ; option = shdr + 20 ; } } else {
                         // int host_call ; OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // StreamIO > ( sections , host_call ) ; if ( host_call
                         // < z . dataWindow ( ) . min . y || host_call > z .
                         // dataWindow ( ) . max . y ) { throw IEX_NAMESPACE : :
                         // IoExc ( "y out of range" ) ; } host_call -= z .
                         // dataWindow ( ) . min . y ; host_call /= rowsizes [
                         // partNumber ] ; if ( host_call < 0 || host_call >=
                         // int ( rec [ partNumber ] -> chunkOffsets . size ( )
                         // ) ) { throw IEX_NAMESPACE : : IoExc ( "chunk index
                         // out of range" ) ; } rec [ partNumber ] ->
                         // chunkOffsets [ host_call ] = chunk_start ; if ( z .
                         // type ( ) == DEEPSCANLINE ) { Int64 x0 ; Int64
                         // bits_per_pixel ; OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // StreamIO > ( sections , x0 ) ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                         // sections , bits_per_pixel ) ; option = x0 +
                         // bits_per_pixel + 28 ; } else { int shdr ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                         // sections , shdr ) ; option = shdr + 8 ; } } if (
                         // isMultiPart ( version ) ) { chunk_start += 4 ; }
                         // chunk_start += option ; sections . seekg (
                         // chunk_start ) ; } } catch ( ... ) { // // Suppress
                         // all exceptions.  This functions is // called only to
                         // reconstruct the line offset // table for incomplete
                         // files, and exceptions // are likely. // } // copy
                         // tiled part data back to chunk offsets for ( size_t
                         // partNumber = 0 ; partNumber < rec . size ( ) ;
                         // partNumber ++ ) { if ( tileOffsets [ partNumber ] )
                         // { size_t pos = 0 ; temp < temp < temp < Int64 > > >
                         // red_primary = tileOffsets [ partNumber ] ->
                         // getOffsets ( ) ; for ( size_t l = 0 ; l <
                         // red_primary . size ( ) ; l ++ ) for ( size_t y = 0 ;
                         // y < red_primary [ l ] . size ( ) ; y ++ ) for (
                         // size_t req = 0 ; req < red_primary [ l ] [ y ] .
                         // size ( ) ; req ++ ) { rec [ partNumber ] ->
                         // chunkOffsets [ pos ] = red_primary [ l ] [ y ] [ req
                         // ] ; pos ++ ; } delete tileOffsets [ partNumber ] ; }
                         // } sections . clear ( ) ; sections . seekg ( pi ) ; }