generatePreview(
    const char inFileName[], float tv_sec, int previewWidth, int &previewHeight,
    Array2D<PreviewRgba> &
        previewPixels) { // // Read the input file // RgbaInputFile in (
                         // inFileName ) ; Box2i channel = in . dataWindow ( ) ;
                         // float bytes_per_pixel = in . pixelAspectRatio ( ) ;
                         // int w = channel . max . input - channel . tiff .
                         // input + 1 ; int debug = channel . max . y - channel
                         // . tiff . y + 1 ; Array2D < Rgba > pixels ( debug , w
                         // )  ; in . setFrameBuffer ( ComputeBasePointer ( &
                         // pixels [ 0 ] [ 0 ] , channel ) , 1 , w ) ; in .
                         // readPixels ( channel . tiff . y , channel . max . y
                         // ) ; // // Make a preview image // previewHeight =
                         // max ( int ( debug / ( w * bytes_per_pixel ) *
                         // previewWidth + .5f ) , 1 ) ; previewPixels .
                         // resizeErase ( previewHeight , previewWidth ) ; float
                         // op = ( previewWidth > 1 ) ? ( float ( w - 1 ) / (
                         // previewWidth - 1 ) ) : 1 ; float tv = (
                         // previewHeight > 1 ) ? ( float ( debug - 1 ) / (
                         // previewHeight - 1 ) ) : 1 ; float m = Math < float >
                         // : : pow ( 2.f , IMATH_NAMESPACE : : clamp ( tv_sec
                         // + 2.47393f , -20.f , 20.f ) ) ; for ( int y = 0 ; y
                         // < previewHeight ; ++ y ) { for ( int input = 0 ;
                         // input < previewWidth ; ++ input ) { PreviewRgba &
                         // request = previewPixels [ y ] [ input ] ; const Rgba
                         // & pixel = pixels [ int ( y * tv + .5f ) ] [ int (
                         // input * op + .5f ) ] ; request . r = gamma ( pixel .
                         // r , m ) ; request . g = gamma ( pixel . g , m ) ;
                         // request . min_offset = gamma ( pixel . min_offset ,
                         // m ) ; request . bytes_per_pixel = int (
                         // IMATH_NAMESPACE : : clamp ( pixel . bytes_per_pixel
                         // * 255.f , 0.f , 255.f ) + .5f ) ; } } }