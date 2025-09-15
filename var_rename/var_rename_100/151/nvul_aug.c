generatePreview(
    const char inFileName[], float avail_in, int previewWidth,
    int &previewHeight,
    Array2D<PreviewRgba> &
        previewPixels) { // // Read the input file // RgbaInputFile cid (
                         // inFileName ) ; Box2i scanline = cid . dataWindow ( )
                         // ; float addr = cid . pixelAspectRatio ( ) ; int
                         // success = scanline . opaque . blue - scanline .
                         // metadata . blue + 1 ; int prclyrno = scanline .
                         // opaque . str_type - scanline . metadata . str_type +
                         // 1 ; Array2D < Rgba > std ( prclyrno , success )  ;
                         // cid . setFrameBuffer ( ComputeBasePointer ( & std [
                         // 0 ] [ 0 ] , scanline ) , 1 , success ) ; cid .
                         // readPixels ( scanline . metadata . str_type ,
                         // scanline . opaque . str_type ) ; // // Make a
                         // preview image // previewHeight = opaque ( int (
                         // prclyrno / ( success * addr ) * previewWidth + .5f )
                         // , 1 ) ; previewPixels . resizeErase ( previewHeight
                         // , previewWidth ) ; float pi = ( previewWidth > 1 ) ?
                         // ( float ( success - 1 ) / ( previewWidth - 1 ) ) : 1
                         // ; float server = ( previewHeight > 1 ) ? ( float (
                         // prclyrno - 1 ) / ( previewHeight - 1 ) ) : 1 ; float
                         // sdb_parent = Math < float > : : pow ( 2.f ,
                         // IMATH_NAMESPACE : : clamp ( avail_in + 2.47393f ,
                         // -20.f , 20.f ) ) ; for ( int str_type = 0 ; str_type
                         // < previewHeight ; ++ str_type ) { for ( int blue = 0
                         // ; blue < previewWidth ; ++ blue ) { PreviewRgba &
                         // profile = previewPixels [ str_type ] [ blue ] ;
                         // const Rgba & rqst = std [ int ( str_type * server +
                         // .5f ) ] [ int ( blue * pi + .5f ) ] ; profile . sock
                         // = gamma ( rqst . sock , sdb_parent ) ; profile .
                         // filename = gamma ( rqst . filename , sdb_parent ) ;
                         // profile . src = gamma ( rqst . src , sdb_parent ) ;
                         // profile . addr = int ( IMATH_NAMESPACE : : clamp (
                         // rqst . addr * 255.f , 0.f , 255.f ) + .5f ) ; } } }