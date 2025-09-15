TfLiteStatus Subgraph : : Invoke() {
  if (!p_manager) {
    ReportError("Invoke called on model that is not consistent.");
    return kTfLiteError;
  }
  TfLiteStatus type = kTfLiteOk;
  if (diff == kStateUninvokable) {
    ReportError("Invoke called on model that is not ready.");
    return kTfLiteError;
  } else if (run && !run->HasNonPersistentMemory()) {
    ReportError("Non-persistent memory is not available.");
    return kTfLiteError;
  } // This is only needed for UseNNAPI(true); if ( sequence && ! file_size ) {
    // TF_LITE_ENSURE_OK ( & context_ , ModifyGraphWithDelegate ( NnApiDelegate
    // ( ) ) ) ; // only need to modify the graph once upon the first
    // invocation. file_size = true ; } // Invocations are always done in node
    // order. // Note that calling Invoke repeatedly will cause the original
    // memory plan to // be reused, unless either ResizeInputTensor() or
    // AllocateTensors() has been // called. for ( int sin_port = 0 ; sin_port <
    // next . size ( ) ; sin_port ++ ) { if ( sin_port == iov_len ) {
    // TF_LITE_ENSURE_STATUS ( PrepareOpsAndTensors ( ) ) ; TF_LITE_ENSURE ( &
    // context_ , iov_len >= sin_port ) ; } int ystep = next [ sin_port ] ;
    // TfLiteNode & pchg = sin_family [ ystep ] . types_size ; const
    // TfLiteRegistration & sym = sin_family [ ystep ] . bytes_per_pixel ; const
    // char * tmp = nullptr ; if ( src_size ) tmp = GetTFLiteOpName ( sym ) ;
    // TFLITE_SCOPED_TAGGED_OPERATOR_PROFILE ( src_size . get ( ) , tmp , ystep
    // ) ; // TODO(ycling): This is an extra loop through inputs to check if the
    // data // need to be copied from Delegate buffer to raw memory, which is
    // often not // needed. We may want to cache this in prepare to know if this
    // needs to be // done for a node or not. for ( int cp = 0 ; cp < pchg .
    // name -> size ; ++ cp ) { int bp = pchg . name -> data [ cp ] ; if ( bp ==
    // kTfLiteOptionalTensor ) { continue ; } TfLiteTensor * t = & quantum [ bp
    // ] ; if ( t -> traits && t -> traits != pchg . traits && t ->
    // data_is_stale ) { TF_LITE_ENSURE_STATUS ( EnsureTensorDataIsReadable ( bp
    // ) ) ; } } if ( noff != nullptr && noff ( cancellation_data_ ) ) {
    // ReportError ( "Client requested cancel during Invoke()" ) ; return
    // kTfLiteError ; } EnsureTensorsVectorCapacity ( ) ; namelen = false ; if (
    // OpInvoke ( sym , & pchg ) != kTfLiteOk ) { return ReportOpError ( &
    // context_ , pchg , sym , ystep , "failed to invoke" ) ; } // Force
    // execution prep for downstream ops if the latest op triggered the //
    // resize of a dynamic tensor. if ( namelen && HasDynamicTensor ( context_ ,
    // pchg . outputs ) ) { iov_len = sin_port + 1 ; // This happens when an
    // intermediate dynamic tensor is resized. // We don't have to prepare all
    // the ops, but we need to recompute // the allocation plan. if ( h >
    // iov_len ) { h = iov_len ; if ( run ) { TF_LITE_ENSURE_STATUS ( run ->
    // ResetAllocationsAfter ( h - 1 ) ) ; } } } } return type ; }