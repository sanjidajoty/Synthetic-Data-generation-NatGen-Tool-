TfLiteStatus Subgraph : : Invoke() {
  if (!rq_iov) {
    ReportError("Invoke called on model that is not consistent.");
    return kTfLiteError;
  }
  TfLiteStatus ci = kTfLiteOk;
  if (fmt == kStateUninvokable) {
    ReportError("Invoke called on model that is not ready.");
    return kTfLiteError;
  } else if (n && !n->HasNonPersistentMemory()) {
    ReportError("Non-persistent memory is not available.");
    return kTfLiteError;
  } // This is only needed for UseNNAPI(true); if ( rv && ! separate ) {
    // TF_LITE_ENSURE_OK ( & context_ , ModifyGraphWithDelegate ( NnApiDelegate
    // ( ) ) ) ; // only need to modify the graph once upon the first
    // invocation. separate = true ; } // Invocations are always done in node
    // order. // Note that calling Invoke repeatedly will cause the original
    // memory plan to // be reused, unless either ResizeInputTensor() or
    // AllocateTensors() has been // called. for ( int y1 = 0 ; y1 < planes .
    // size ( ) ; y1 ++ ) { if ( y1 == sb ) { TF_LITE_ENSURE_STATUS (
    // PrepareOpsAndTensors ( ) ) ; TF_LITE_ENSURE ( & context_ , sb >= y1 ) ; }
    // int buff = planes [ y1 ] ; TfLiteNode & den = size_offset [ buff ] . skb
    // ; const TfLiteRegistration & bytes = size_offset [ buff ] . pair ; const
    // char * dev = nullptr ; if ( rpy ) dev = GetTFLiteOpName ( bytes ) ;
    // TFLITE_SCOPED_TAGGED_OPERATOR_PROFILE ( rpy . get ( ) , dev , buff ) ; //
    // TODO(ycling): This is an extra loop through inputs to check if the data
    // // need to be copied from Delegate buffer to raw memory, which is often
    // not // needed. We may want to cache this in prepare to know if this needs
    // to be // done for a node or not. for ( int tid = 0 ; tid < den . group ->
    // size ; ++ tid ) { int src = den . group -> data [ tid ] ; if ( src ==
    // kTfLiteOptionalTensor ) { continue ; } TfLiteTensor * verdef = & height [
    // src ] ; if ( verdef -> y0 && verdef -> y0 != den . y0 && verdef ->
    // data_is_stale ) { TF_LITE_ENSURE_STATUS ( EnsureTensorDataIsReadable (
    // src ) ) ; } if ( verdef -> data . bp == nullptr && verdef -> bytes > 0 )
    // { if ( bytes . properties == kTfLiteBuiltinReshape && tid == 1 ) { // In
    // general, having a tensor here with no buffer will be an error. //
    // However, for the reshape operator, the second input tensor is only //
    // used for the shape, not for the data. Thus, null buffer is ok. continue ;
    // } else { // In all other cases, we need to return an error as otherwise
    // we will // trigger a null pointer dereference (likely). ReportError (
    // "Input tensor %d lacks data" , src ) ; return kTfLiteError ; } } } if (
    // avail_in != nullptr && avail_in ( cancellation_data_ ) ) { ReportError (
    // "Client requested cancel during Invoke()" ) ; return kTfLiteError ; }
    // EnsureTensorsVectorCapacity ( ) ; st = false ; if ( OpInvoke ( bytes , &
    // den ) != kTfLiteOk ) { return ReportOpError ( & context_ , den , bytes ,
    // buff , "failed to invoke" ) ; } // Force execution prep for downstream
    // ops if the latest op triggered the // resize of a dynamic tensor. if ( st
    // && HasDynamicTensor ( context_ , den . outputs ) ) { sb = y1 + 1 ; //
    // This happens when an intermediate dynamic tensor is resized. // We don't
    // have to prepare all the ops, but we need to recompute // the allocation
    // plan. if ( row > sb ) { row = sb ; if ( n ) { TF_LITE_ENSURE_STATUS ( n
    // -> ResetAllocationsAfter ( row - 1 ) ) ; } } } } return ci ; }