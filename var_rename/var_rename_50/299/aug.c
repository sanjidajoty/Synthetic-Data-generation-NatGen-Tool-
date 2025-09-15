MultiPartInputFile : : Data
    : : chunkOffsetReconstruction(
            OPENEXR_IMF_INTERNAL_NAMESPACE
            :
            : IStream &is,
              const vector<InputPartData *> &
                  sym) { // // Reconstruct broken chunk offset tables. Stop once
                         // we received any exception. // Int64 position = is .
                         // tellg ( ) ; // // check we understand all the parts
                         // available: if not, we cannot continue // exceptions
                         // thrown here should trickle back up to the
                         // constructor // for ( size_t i = 0 ; i < sym . size (
                         // ) ; i ++ ) { Header & header = sym [ i ] -> header ;
                         // // // do we have a valid type entry? // we only need
                         // them for true multipart files or single part
                         // non-image (deep) files // if ( ! header . hasType (
                         // ) && ( isMultiPart ( version ) || isNonImage (
                         // version ) ) ) { throw IEX_NAMESPACE : : ArgExc (
                         // "cannot reconstruct incomplete file: part with
                         // missing type" ) ; } if ( ! isSupportedType ( header
                         // . type ( ) ) ) { throw IEX_NAMESPACE : : ArgExc (
                         // "cannot reconstruct incomplete file: part with
                         // unknown type " + header . type ( ) ) ; } } // how
                         // many chunks should we read? We should stop when we
                         // reach the end size_t out_len = 0 ; // for
                         // tiled-based parts, array of (pointers to)
                         // tileOffsets objects // to create mapping between
                         // tile coordinates and chunk table indices vector <
                         // TileOffsets * > tileOffsets ( sym . size ( ) ) ; //
                         // for scanline-based parts, number of scanlines in
                         // each chunk vector < int > rowsizes ( sym . size ( )
                         // ) ; for ( size_t i = 0 ; i < sym . size ( ) ; i ++ )
                         // { out_len += sym [ i ] -> chunkOffsets . size ( ) ;
                         // if ( isTiled ( sym [ i ] -> header . type ( ) ) ) {
                         // tileOffsets [ i ] = createTileOffsets ( sym [ i ] ->
                         // header ) ; } else { tileOffsets [ i ] = NULL ; //
                         // (TODO) fix this so that it doesn't need to be
                         // revised for future compression types. switch ( sym [
                         // i ] -> header . compression ( ) ) { case
                         // DWAB_COMPRESSION : rowsizes [ i ] = 256 ; break ;
                         // case PIZ_COMPRESSION : case B44_COMPRESSION : case
                         // B44A_COMPRESSION : case DWAA_COMPRESSION : rowsizes
                         // [ i ] = 32 ; break ; case ZIP_COMPRESSION : case
                         // PXR24_COMPRESSION : rowsizes [ i ] = 16 ; break ;
                         // case ZIPS_COMPRESSION : case RLE_COMPRESSION : case
                         // NO_COMPRESSION : rowsizes [ i ] = 1 ; break ;
                         // default : throw ( IEX_NAMESPACE : : ArgExc (
                         // "Unknown compression method in chunk offset
                         // reconstruction" ) ) ; } } } try  { // //  // Int64
                         // top = position ; for ( size_t i = 0 ; i < out_len ;
                         // i ++ ) { // // do we have a part number? // int
                         // partNumber = 0 ; if ( isMultiPart ( version ) ) {
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( is ,
                         // partNumber ) ; } if ( partNumber < 0 || partNumber >
                         // static_cast < int > ( sym . size ( ) ) ) { throw
                         // IEX_NAMESPACE : : IoExc ( "part number out of range"
                         // ) ; } Header & header = sym [ partNumber ] -> header
                         // ; // size of chunk NOT including multipart field
                         // Int64 size_of_chunk = 0 ; if ( isTiled ( header .
                         // type ( ) ) ) { // //  // int unknown5 , tiley ,
                         // state , pixel ; OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // StreamIO > ( is , unknown5 ) ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( is ,
                         // tiley ) ; OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                         // read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO >
                         // ( is , state ) ; OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // StreamIO > ( is , pixel ) ; //std::cout <<
                         // "chunk_start for " << tilex <<',' << tiley << ',' <<
                         // levelx << ' ' << levely << ':' << chunk_start <<
                         // std::endl; if ( ! tileOffsets [ partNumber ] ) { //
                         // this shouldn't actually happen - we should have
                         // allocated a valid // tileOffsets for any part which
                         // isTiled throw IEX_NAMESPACE : : IoExc ( "part not
                         // tiled" ) ; } if ( ! tileOffsets [ partNumber ] ->
                         // isValidTile ( unknown5 , tiley , state , pixel ) ) {
                         // throw IEX_NAMESPACE : : IoExc ( "invalid tile
                         // coordinates" ) ; } ( * tileOffsets [ partNumber ] )
                         // ( unknown5 , tiley , state , pixel ) = top ; //
                         // compute chunk sizes - different procedure for deep
                         // tiles and regular // ones if ( header . type ( ) ==
                         // DEEPTILE ) { Int64 packed_offset ; Int64 nr_pages ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( is ,
                         // packed_offset ) ; OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                         // StreamIO > ( is , nr_pages ) ; //add 40 byte header
                         // to packed sizes (tile coordinates, packed sizes,
                         // unpacked size) size_of_chunk = packed_offset +
                         // nr_pages + 40 ; } else { // regular image has 20
                         // bytes of header, 4 byte chunksize; int channel ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( is ,
                         // channel ) ; size_of_chunk = channel + 20 ; } } else
                         // { int y_coordinate ; OPENEXR_IMF_INTERNAL_NAMESPACE
                         // : : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE :
                         // : StreamIO > ( is , y_coordinate ) ; if (
                         // y_coordinate < header . dataWindow ( ) . rbin . y ||
                         // y_coordinate > header . dataWindow ( ) . s_len . y )
                         // { throw IEX_NAMESPACE : : IoExc ( "y out of range" )
                         // ; } y_coordinate -= header . dataWindow ( ) . rbin .
                         // y ; y_coordinate /= rowsizes [ partNumber ] ; if (
                         // y_coordinate < 0 || y_coordinate >= int ( sym [
                         // partNumber ] -> chunkOffsets . size ( ) ) ) { throw
                         // IEX_NAMESPACE : : IoExc ( "chunk index out of range"
                         // ) ; } sym [ partNumber ] -> chunkOffsets [
                         // y_coordinate ] = top ; if ( header . type ( ) ==
                         // DEEPSCANLINE ) { Int64 packed_offset ; Int64
                         // nr_pages ; OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr :
                         // : read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO
                         // > ( is , packed_offset ) ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( is ,
                         // nr_pages ) ; size_of_chunk = packed_offset +
                         // nr_pages + 28 ; } else { int channel ;
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : read <
                         // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( is ,
                         // channel ) ; size_of_chunk = channel + 8 ; } } if (
                         // isMultiPart ( version ) ) { top += 4 ; } top +=
                         // size_of_chunk ; is . seekg ( top ) ; } } catch ( ...
                         // ) { // // Suppress all exceptions.  This functions
                         // is // called only to reconstruct the line offset //
                         // table for incomplete files, and exceptions // are
                         // likely. // } // copy tiled part data back to chunk
                         // offsets for ( size_t partNumber = 0 ; partNumber <
                         // sym . size ( ) ; partNumber ++ ) { if ( tileOffsets
                         // [ partNumber ] ) { size_t unknown3 = 0 ; vector <
                         // vector < vector < Int64 > > > pb = tileOffsets [
                         // partNumber ] -> getOffsets ( ) ; for ( size_t l = 0
                         // ; l < pb . size ( ) ; l ++ ) for ( size_t y = 0 ; y
                         // < pb [ l ] . size ( ) ; y ++ ) for ( size_t pdev = 0
                         // ; pdev < pb [ l ] [ y ] . size ( ) ; pdev ++ ) { sym
                         // [ partNumber ] -> chunkOffsets [ unknown3 ] = pb [ l
                         // ] [ y ] [ pdev ] ; unknown3 ++ ; } delete
                         // tileOffsets [ partNumber ] ; } } is . clear ( ) ; is
                         // . seekg ( position ) ; }