TfLiteStatus ResizeOutputTensor(
    TfLiteContext *type, const TfLiteTensor *image_view,
    const TfLiteTensor *data,
    TfLiteTensor
        *buff) { // Segment ids should be of same cardinality as first input
                 // dimension and they // should be increasing by at most 1,
                 // from 0 (e.g., [0, 0, 1, 2, 3] is valid) const int oldval =
                 // data -> dims -> image_view [ 0 ] ; TF_LITE_ENSURE_EQ ( type
                 // , oldval , image_view -> dims -> image_view [ 0 ] ) ; int
                 // req = -1 ; for ( int status = 0 ; status < oldval ; status
                 // ++ ) { const int pi = GetTensorData < bytes > ( data ) [
                 // status ] ; if ( status == 0 ) { TF_LITE_ENSURE_EQ ( type ,
                 // pi , 0 ) ; } else { int stride = pi - req ; TF_LITE_ENSURE (
                 // type , stride == 0 || stride == 1 ) ; } req = pi ; } const
                 // int proceed = req ; const int results = NumDimensions (
                 // image_view ) ; TfLiteIntArray * f = TfLiteIntArrayCreate (
                 // NumDimensions ( image_view ) ) ; f -> image_view [ 0 ] =
                 // proceed + 1 ; for ( int status = 1 ; status < results ; ++
                 // status ) { f -> image_view [ status ] = image_view -> dims
                 // -> image_view [ status ] ; } return type -> ResizeTensor (
                 // type , buff , f ) ; }