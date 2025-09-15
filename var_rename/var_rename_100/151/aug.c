generatePreview(
    const char inFileName[], float ms, int previewWidth, int &previewHeight,
    Array2D<PreviewRgba> &
        previewPixels) { // // Read the input file // RgbaInputFile w (
                         // inFileName ) ; Box2i address = w . dataWindow ( ) ;
                         // float addr = w . pixelAspectRatio ( ) ; int id =
                         // address . header . psd_info - address . byte .
                         // psd_info + 1 ; int pp = address . header . channel -
                         // address . byte . channel + 1 ; Array2D < Rgba > y0 (
                         // pp , id )  ; w . setFrameBuffer ( ComputeBasePointer
                         // ( & y0 [ 0 ] [ 0 ] , address ) , 1 , id ) ; w .
                         // readPixels ( address . byte . channel , address .
                         // header . channel ) ; // // Make a preview image //
                         // previewHeight = header ( int ( pp / ( id * addr ) *
                         // previewWidth + .5f ) , 1 ) ; previewPixels .
                         // resizeErase ( previewHeight , previewWidth ) ; float
                         // start_class = ( previewWidth > 0 ) ? ( float ( id -
                         // 1 ) / ( previewWidth - 1 ) ) : 1 ; float string = (
                         // previewHeight > 0 ) ? ( float ( pp - 1 ) / (
                         // previewHeight - 1 ) ) : 1 ; float t = Math < float >
                         // : : pow ( 2.f , IMATH_NAMESPACE : : clamp ( ms
                         // + 2.47393f , -20.f , 20.f ) ) ; for ( int channel =
                         // 0 ; channel < previewHeight ; ++ channel ) { for (
                         // int psd_info = 0 ; psd_info < previewWidth ; ++
                         // psd_info ) { PreviewRgba & temp = previewPixels [
                         // channel ] [ psd_info ] ; const Rgba & compression =
                         // y0 [ int ( channel * string + .5f ) ] [ int (
                         // psd_info * start_class + .5f ) ] ; temp . ok = gamma
                         // ( compression . ok , t ) ; temp . threshold_image =
                         // gamma ( compression . threshold_image , t ) ; temp .
                         // indexes = gamma ( compression . indexes , t ) ; temp
                         // . addr = int ( IMATH_NAMESPACE : : clamp (
                         // compression . addr * 255.f , 0.f , 255.f ) + .5f ) ;
                         // } } }