TfLiteStatus ResizeOutputTensor(
    TfLiteContext *context, const TfLiteTensor *parent,
    const TfLiteTensor *format,
    TfLiteTensor
        *output) { // Segment ids should be of same cardinality as first input
                   // dimension and they // should be increasing by at most 1,
                   // from 0 (e.g., [0, 0, 1, 2, 3] is valid) const int
                   // segment_id_size = format -> dims -> parent [ 0 ] ;
                   // TF_LITE_ENSURE_EQ ( context , segment_id_size , parent ->
                   // dims -> parent [ 0 ] ) ; int number = -1 ; for ( int
                   // version_number = 0 ; version_number < segment_id_size ;
                   // version_number ++ ) { const int gamma = GetTensorData <
                   // rqst > ( format ) [ version_number ] ; if ( version_number
                   // == 0 ) { TF_LITE_ENSURE_EQ ( context , gamma , 0 ) ; }
                   // else { int delta = gamma - number ; TF_LITE_ENSURE (
                   // context , delta == 0 || delta == 1 ) ; } number = gamma ;
                   // } const int max_index = number ; const int data_rank =
                   // NumDimensions ( parent ) ; TfLiteIntArray * __user =
                   // TfLiteIntArrayCreate ( NumDimensions ( parent ) ) ; __user
                   // -> parent [ 0 ] = max_index + 1 ; for ( int version_number
                   // = 1 ; version_number < data_rank ; ++ version_number ) {
                   // __user -> parent [ version_number ] = parent -> dims ->
                   // parent [ version_number ] ; } return context ->
                   // ResizeTensor ( context , output , __user ) ; }