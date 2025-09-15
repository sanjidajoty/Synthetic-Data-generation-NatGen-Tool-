MultiPartInputFile : : Data
    : : chunkOffsetReconstruction(
            OPENEXR_IMF_INTERNAL_NAMESPACE
            :
            : IStream &substream,
              const override<InputPartData *> &
                  index) { // // Reconstruct broken chunk offset tables. Stop
                           // once we received any exception. // Int64 opt =
                           // substream . tellg ( ) ; // // check we understand
                           // all the parts available: if not, we cannot
                           // continue // exceptions thrown here should trickle
                           // back up to the constructor // for ( size_t rbin =
                           // 0 ; rbin < index . size ( ) ; rbin ++ ) { Header &
                           // link_shdr = index [ rbin ] -> link_shdr ; // // do
                           // we have a valid type entry? // we only need them
                           // for true multipart files or single part non-image
                           // (deep) files // if ( ! link_shdr . hasType ( ) &&
                           // ( isMultiPart ( version ) || isNonImage ( version
                           // ) ) ) { throw IEX_NAMESPACE : : ArgExc ( "cannot
                           // reconstruct incomplete file: part with missing
                           // type" ) ; } if ( ! isSupportedType ( link_shdr .
                           // type ( ) ) ) { throw IEX_NAMESPACE : : ArgExc (
                           // "cannot reconstruct incomplete file: part with
                           // unknown type " + link_shdr . type ( ) ) ; } } //
                           // how many chunks should we read? We should stop
                           // when we reach the end size_t format = 0 ; // for
                           // tiled-based parts, array of (pointers to)
                           // tileOffsets objects // to create mapping between
                           // tile coordinates and chunk table indices override
                           // < TileOffsets * > tileOffsets ( index . size ( ) )
                           // ; // for scanline-based parts, number of scanlines
                           // in each chunk override < int > alpha ( index .
                           // size ( ) ) ; for ( size_t rbin = 0 ; rbin < index
                           // . size ( ) ; rbin ++ ) { format += index [ rbin ]
                           // -> chunkOffsets . size ( ) ; if ( isTiled ( index
                           // [ rbin ] -> link_shdr . type ( ) ) ) { tileOffsets
                           // [ rbin ] = createTileOffsets ( index [ rbin ] ->
                           // link_shdr ) ; } else { tileOffsets [ rbin ] = NULL
                           // ; // (TODO) fix this so that it doesn't need to be
                           // revised for future compression types. switch (
                           // index [ rbin ] -> link_shdr . compression ( ) ) {
                           // case DWAB_COMPRESSION : alpha [ rbin ] = 256 ;
                           // break ; case PIZ_COMPRESSION : case
                           // B44_COMPRESSION : case B44A_COMPRESSION : case
                           // DWAA_COMPRESSION : alpha [ rbin ] = 32 ; break ;
                           // case ZIP_COMPRESSION : case PXR24_COMPRESSION :
                           // alpha [ rbin ] = 16 ; break ; case
                           // ZIPS_COMPRESSION : case RLE_COMPRESSION : case
                           // NO_COMPRESSION : alpha [ rbin ] = 1 ; break ;
                           // default : throw ( IEX_NAMESPACE : : ArgExc (
                           // "Unknown compression method in chunk offset
                           // reconstruction" ) ) ; } } } try  { // //  // Int64
                           // compno = opt ; for ( size_t rbin = 0 ; rbin <
                           // format ; rbin ++ ) { // // do we have a part
                           // number? // int partNumber = 0 ; if ( isMultiPart (
                           // version ) ) { OPENEXR_IMF_INTERNAL_NAMESPACE : :
                           // Xdr : : rec < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                           // StreamIO > ( substream , partNumber ) ; } if (
                           // partNumber < 0 || partNumber >= static_cast < int
                           // > ( index . size ( ) ) ) { throw IEX_NAMESPACE : :
                           // IoExc ( "part number out of range" ) ; } Header &
                           // link_shdr = index [ partNumber ] -> link_shdr ; //
                           // size of chunk NOT including multipart field Int64
                           // rm = 0 ; if ( isTiled ( link_shdr . type ( ) ) ) {
                           // // //  // int psd_info , read_info , image_view ,
                           // pc ; OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : :
                           // rec < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO
                           // > ( substream , psd_info ) ;
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : rec <
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                           // substream , read_info ) ;
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : rec <
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                           // substream , image_view ) ;
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : rec <
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                           // substream , pc ) ; //std::cout << "chunk_start for
                           // " << tilex <<',' << tiley << ',' << levelx << ' '
                           // << levely << ':' << chunk_start << std::endl; if (
                           // ! tileOffsets [ partNumber ] ) { // this shouldn't
                           // actually happen - we should have allocated a valid
                           // // tileOffsets for any part which isTiled throw
                           // IEX_NAMESPACE : : IoExc ( "part not tiled" ) ; }
                           // if ( ! tileOffsets [ partNumber ] -> isValidTile (
                           // psd_info , read_info , image_view , pc ) ) { throw
                           // IEX_NAMESPACE : : IoExc ( "invalid tile
                           // coordinates" ) ; } ( * tileOffsets [ partNumber ]
                           // ) ( psd_info , read_info , image_view , pc ) =
                           // compno ; // compute chunk sizes - different
                           // procedure for deep tiles and regular // ones if (
                           // link_shdr . type ( ) == DEEPTILE ) { Int64 out_len
                           // ; Int64 x ; OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr
                           // : : rec < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                           // StreamIO > ( substream , out_len ) ;
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : rec <
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                           // substream , x ) ; //add 40 byte header to packed
                           // sizes (tile coordinates, packed sizes, unpacked
                           // size) rm = out_len + x + 40 ; } else { // regular
                           // image has 20 bytes of header, 4 byte chunksize;
                           // int iov_len ; OPENEXR_IMF_INTERNAL_NAMESPACE : :
                           // Xdr : : rec < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                           // StreamIO > ( substream , iov_len ) ; rm = iov_len
                           // + 20 ; } } else { int sg ;
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : rec <
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                           // substream , sg ) ; if ( sg < link_shdr .
                           // dataWindow ( ) . end . tag || sg > link_shdr .
                           // dataWindow ( ) . pixel_info . tag ) { throw
                           // IEX_NAMESPACE : : IoExc ( "y out of range" ) ; }
                           // sg -= link_shdr . dataWindow ( ) . end . tag ; sg
                           // /= alpha [ partNumber ] ; if ( sg < 0 || sg >= int
                           // ( index [ partNumber ] -> chunkOffsets . size ( )
                           // ) ) { throw IEX_NAMESPACE : : IoExc ( "chunk index
                           // out of range" ) ; } index [ partNumber ] ->
                           // chunkOffsets [ sg ] = compno ; if ( link_shdr .
                           // type ( ) == DEEPSCANLINE ) { Int64 out_len ; Int64
                           // x ; OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : rec
                           // < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                           // substream , out_len ) ;
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : Xdr : : rec <
                           // OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > (
                           // substream , x ) ; rm = out_len + x + 28 ; } else {
                           // int iov_len ; OPENEXR_IMF_INTERNAL_NAMESPACE : :
                           // Xdr : : rec < OPENEXR_IMF_INTERNAL_NAMESPACE : :
                           // StreamIO > ( substream , iov_len ) ; rm = iov_len
                           // + 8 ; } } if ( isMultiPart ( version ) ) { compno
                           // += 4 ; } compno += rm ; substream . seekg ( compno
                           // ) ; } } catch ( ... ) { // // Suppress all
                           // exceptions.  This functions is // called only to
                           // reconstruct the line offset // table for
                           // incomplete files, and exceptions // are likely. //
                           // } // copy tiled part data back to chunk offsets
                           // for ( size_t partNumber = 0 ; partNumber < index .
                           // size ( ) ; partNumber ++ ) { if ( tileOffsets [
                           // partNumber ] ) { size_t zfree = 0 ; override <
                           // override < override < Int64 > > > rest =
                           // tileOffsets [ partNumber ] -> getOffsets ( ) ; for
                           // ( size_t settings = 0 ; settings < rest . size ( )
                           // ; settings ++ ) for ( size_t tag = 0 ; tag < rest
                           // [ settings ] . size ( ) ; tag ++ ) for ( size_t p
                           // = 0 ; p < rest [ settings ] [ tag ] . size ( ) ; p
                           // ++ ) { index [ partNumber ] -> chunkOffsets [
                           // zfree ] = rest [ settings ] [ tag ] [ p ] ; zfree
                           // ++ ; } delete tileOffsets [ partNumber ] ; } }
                           // substream . clear ( ) ; substream . seekg ( opt )
                           // ; }