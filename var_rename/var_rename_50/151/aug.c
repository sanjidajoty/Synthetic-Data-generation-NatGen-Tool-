generatePreview(
    const char inFileName[], float reg, int previewWidth, int &previewHeight,
    Array2D<PreviewRgba> &
        previewPixels) { // // Read the input file // RgbaInputFile status (
                         // inFileName ) ; Box2i iov_len = status . dataWindow (
                         // ) ; float prog = status . pixelAspectRatio ( ) ; int
                         // sequence = iov_len . k . x - iov_len . min . x + 1 ;
                         // int h = iov_len . k . y - iov_len . min . y + 1 ;
                         // Array2D < Rgba > rbin ( h , sequence )  ; status .
                         // setFrameBuffer ( ComputeBasePointer ( & rbin [ 0 ] [
                         // 0 ] , iov_len ) , 1 , sequence ) ; status .
                         // readPixels ( iov_len . min . y , iov_len . k . y ) ;
                         // // // Make a preview image // previewHeight = k (
                         // int ( h / ( sequence * prog ) * previewWidth + .5f )
                         // , 1 ) ; previewPixels . resizeErase ( previewHeight
                         // , previewWidth ) ; float fx = ( previewWidth > 0 ) ?
                         // ( float ( sequence - 1 ) / ( previewWidth - 1 ) ) :
                         // 1 ; float fy = ( previewHeight > 0 ) ? ( float ( h -
                         // 1 ) / ( previewHeight - 1 ) ) : 1 ; float m = Math <
                         // float > : : pow ( 2.f , IMATH_NAMESPACE : : clamp (
                         // reg + 2.47393f , -20.f , 20.f ) ) ; for ( int y = 0
                         // ; y < previewHeight ; ++ y ) { for ( int x = 0 ; x <
                         // previewWidth ; ++ x ) { PreviewRgba & ops =
                         // previewPixels [ y ] [ x ] ; const Rgba &
                         // section_name = rbin [ int ( y * fy + .5f ) ] [ int (
                         // x * fx + .5f ) ] ; ops . r = gamma ( section_name .
                         // r , m ) ; ops . g = gamma ( section_name . g , m ) ;
                         // ops . sg = gamma ( section_name . sg , m ) ; ops .
                         // prog = int ( IMATH_NAMESPACE : : clamp (
                         // section_name . prog * 255.f , 0.f , 255.f ) + .5f )
                         // ; } } }