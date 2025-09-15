MultiPartInputFile : : Data
    : : chunkOffsetReconstruction(
            OPENEXR_IMF_INTERNAL_NAMESPACE
            :
            : IStream &number_pixels,
              const chunk<InputPartData *> &
                  section_name) { // // Reconstruct broken chunk offset tables.
                                  // Stop once we received any exception. //
                                  // Int64 start_class = number_pixels . tellg (
                                  // ) ; // // check we understand all the parts
                                  // available: if not, we cannot continue //
                                  // exceptions thrown here should trickle back
                                  // up to the constructor // for ( size_t
                                  // __user = 0 ; __user < section_name . size (
                                  // ) ; __user ++ ) { Header & end =
                                  // section_name [ __user ] -> end ; // // do
                                  // we have a valid type entry? // we only need
                                  // them for true multipart files or single
                                  // part non-image (deep) files // if ( ! end .
                                  // hasType ( ) && ( isMultiPart ( version ) ||
                                  // isNonImage ( version ) ) ) { throw
                                  // IEX_NAMESPACE : : ArgExc ( "cannot
                                  // reconstruct incomplete file: part with
                                  // missing type" ) ; } if ( ! isSupportedType
                                  // ( end . type ( ) ) ) { throw IEX_NAMESPACE
                                  // : : ArgExc ( "cannot reconstruct incomplete
                                  // file: part with unknown type " + end . type
                                  // ( ) ) ; } } // how many chunks should we
                                  // read? We should stop when we reach the end
                                  // size_t pmt = 0 ; // for tiled-based parts,
                                  // array of (pointers to) tileOffsets objects
                                  // // to create mapping between tile
                                  // coordinates and chunk table indices chunk <
                                  // TileOffsets * > tileOffsets ( section_name
                                  // . size ( ) ) ; // for scanline-based parts,
                                  // number of scanlines in each chunk chunk <
                                  // int > file ( section_name . size ( ) ) ;
                                  // for ( size_t __user = 0 ; __user <
                                  // section_name . size ( ) ; __user ++ ) { pmt
                                  // += section_name [ __user ] -> chunkOffsets
                                  // . size ( ) ; if ( isTiled ( section_name [
                                  // __user ] -> end . type ( ) ) ) {
                                  // tileOffsets [ __user ] = createTileOffsets
                                  // ( section_name [ __user ] -> end ) ; } else
                                  // { tileOffsets [ __user ] = NULL ; // (TODO)
                                  // fix this so that it doesn't need to be
                                  // revised for future compression types.
                                  // switch ( section_name [ __user ] -> end .
                                  // compression ( ) ) { case DWAB_COMPRESSION :
                                  // file [ __user ] = 256 ; break ; case
                                  // PIZ_COMPRESSION : case B44_COMPRESSION :
                                  // case B44A_COMPRESSION : case
                                  // DWAA_COMPRESSION : file [ __user ] = 32 ;
                                  // break ; case ZIP_COMPRESSION : case
                                  // PXR24_COMPRESSION : file [ __user ] = 16 ;
                                  // break ; case ZIPS_COMPRESSION : case
                                  // RLE_COMPRESSION : case NO_COMPRESSION :
                                  // file [ __user ] = 1 ; break ; default :
                                  // throw ( IEX_NAMESPACE : : ArgExc ( "Unknown
                                  // compression method in chunk offset
                                  // reconstruction" ) ) ; } } } try  { // // //
                                  // Int64 parent = start_class ; for ( size_t
                                  // __user = 0 ; __user < pmt ; __user ++ ) {
                                  // // // do we have a part number? // int
                                  // partNumber = 0 ; if ( isMultiPart ( version
                                  // ) ) { OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // Xdr : : order <
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO
                                  // > ( number_pixels , partNumber ) ; } if (
                                  // partNumber < 0 || partNumber > static_cast
                                  // < int > ( section_name . size ( ) ) ) {
                                  // throw IEX_NAMESPACE : : IoExc ( "part
                                  // number out of range" ) ; } Header & end =
                                  // section_name [ partNumber ] -> end ; //
                                  // size of chunk NOT including multipart field
                                  // Int64 mid = 0 ; if ( isTiled ( end . type (
                                  // ) ) ) { // //  // int ystep , green_primary
                                  // , version_number , planes ;
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                                  // order < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // StreamIO > ( number_pixels , ystep ) ;
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                                  // order < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // StreamIO > ( number_pixels , green_primary
                                  // ) ; OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr
                                  // : : order < OPENEXR_IMF_INTERNAL_NAMESPACE
                                  // : : StreamIO > ( number_pixels ,
                                  // version_number ) ;
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                                  // order < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // StreamIO > ( number_pixels , planes ) ;
                                  // //std::cout << "chunk_start for " << tilex
                                  // <<',' << tiley << ',' << levelx << ' ' <<
                                  // levely << ':' << chunk_start << std::endl;
                                  // if ( ! tileOffsets [ partNumber ] ) { //
                                  // this shouldn't actually happen - we should
                                  // have allocated a valid // tileOffsets for
                                  // any part which isTiled throw IEX_NAMESPACE
                                  // : : IoExc ( "part not tiled" ) ; } if ( !
                                  // tileOffsets [ partNumber ] -> isValidTile (
                                  // ystep , green_primary , version_number ,
                                  // planes ) ) { throw IEX_NAMESPACE : : IoExc
                                  // ( "invalid tile coordinates" ) ; } ( *
                                  // tileOffsets [ partNumber ] ) ( ystep ,
                                  // green_primary , version_number , planes ) =
                                  // parent ; // compute chunk sizes - different
                                  // procedure for deep tiles and regular //
                                  // ones if ( end . type ( ) == DEEPTILE ) {
                                  // Int64 output_len ; Int64 buff ;
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                                  // order < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // StreamIO > ( number_pixels , output_len ) ;
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                                  // order < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // StreamIO > ( number_pixels , buff ) ; //add
                                  // 40 byte header to packed sizes (tile
                                  // coordinates, packed sizes, unpacked size)
                                  // mid = output_len + buff + 40 ; } else { //
                                  // regular image has 20 bytes of header, 4
                                  // byte chunksize; int rest ;
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                                  // order < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // StreamIO > ( number_pixels , rest ) ; mid =
                                  // rest + 20 ; } } else { int param ;
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                                  // order < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // StreamIO > ( number_pixels , param ) ; if (
                                  // param < end . dataWindow ( ) . tv_usec . rs
                                  // || param > end . dataWindow ( ) . inode .
                                  // rs ) { throw IEX_NAMESPACE : : IoExc ( "y
                                  // out of range" ) ; } param -= end .
                                  // dataWindow ( ) . tv_usec . rs ; param /=
                                  // file [ partNumber ] ; if ( param < 0 ||
                                  // param >= int ( section_name [ partNumber ]
                                  // -> chunkOffsets . size ( ) ) ) { throw
                                  // IEX_NAMESPACE : : IoExc ( "chunk index out
                                  // of range" ) ; } section_name [ partNumber ]
                                  // -> chunkOffsets [ param ] = parent ; if (
                                  // end . type ( ) == DEEPSCANLINE ) { Int64
                                  // output_len ; Int64 buff ;
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                                  // order < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // StreamIO > ( number_pixels , output_len ) ;
                                  // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                                  // order < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                                  // StreamIO > ( number_pixels , buff ) ; mid =
                                  // output_len + buff + 28 ; } else { int rest
                                  // ; OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr :
                                  // : order < OPENEXR_IMF_INTERNAL_NAMESPACE :
                                  // : StreamIO > ( number_pixels , rest ) ; mid
                                  // = rest + 8 ; } } if ( isMultiPart ( version
                                  // ) ) { parent += 4 ; } parent += mid ;
                                  // number_pixels . seekg ( parent ) ; } }
                                  // catch ( ... ) { // // Suppress all
                                  // exceptions.  This functions is // called
                                  // only to reconstruct the line offset //
                                  // table for incomplete files, and exceptions
                                  // // are likely. // } // copy tiled part data
                                  // back to chunk offsets for ( size_t
                                  // partNumber = 0 ; partNumber < section_name
                                  // . size ( ) ; partNumber ++ ) { if (
                                  // tileOffsets [ partNumber ] ) { size_t
                                  // packets = 0 ; chunk < chunk < chunk < Int64
                                  // > > > avpkt = tileOffsets [ partNumber ] ->
                                  // getOffsets ( ) ; for ( size_t af = 0 ; af <
                                  // avpkt . size ( ) ; af ++ ) for ( size_t rs
                                  // = 0 ; rs < avpkt [ af ] . size ( ) ; rs ++
                                  // ) for ( size_t rv = 0 ; rv < avpkt [ af ] [
                                  // rs ] . size ( ) ; rv ++ ) { section_name [
                                  // partNumber ] -> chunkOffsets [ packets ] =
                                  // avpkt [ af ] [ rs ] [ rv ] ; packets ++ ; }
                                  // delete tileOffsets [ partNumber ] ; } }
                                  // number_pixels . clear ( ) ; number_pixels .
                                  // seekg ( start_class ) ; }