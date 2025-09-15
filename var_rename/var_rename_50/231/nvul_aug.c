TfLiteStatus Subgraph : : Invoke() {
  if (!consistent_) {
    ReportError("Invoke called on model that is not consistent.");
    return kTfLiteError;
  }
  TfLiteStatus status = kTfLiteOk;
  if (result == kStateUninvokable) {
    ReportError("Invoke called on model that is not ready.");
    return kTfLiteError;
  } else if (tiff && !tiff->HasNonPersistentMemory()) {
    ReportError("Non-persistent memory is not available.");
    return kTfLiteError;
  } // This is only needed for UseNNAPI(true); if ( should_apply_nnapi_delegate_
    // && ! applied_nnapi_delegate_ ) { TF_LITE_ENSURE_OK ( & context_ ,
    // ModifyGraphWithDelegate ( NnApiDelegate ( ) ) ) ; // only need to modify
    // the graph once upon the first invocation. applied_nnapi_delegate_ = true
    // ; } // Invocations are always done in node order. // Note that calling
    // Invoke repeatedly will cause the original memory plan to // be reused,
    // unless either ResizeInputTensor() or AllocateTensors() has been //
    // called. for ( int execution_plan_index = 0 ; execution_plan_index <
    // avail_in . size ( ) ; execution_plan_index ++ ) { if (
    // execution_plan_index == offsets ) { TF_LITE_ENSURE_STATUS (
    // PrepareOpsAndTensors ( ) ) ; TF_LITE_ENSURE ( & context_ , offsets >=
    // execution_plan_index ) ; } int y1 = avail_in [ execution_plan_index ] ;
    // TfLiteNode & s_addr = ssl [ y1 ] . first ; const TfLiteRegistration &
    // registration = ssl [ y1 ] . second ; const char * bpp = nullptr ; if (
    // mode ) bpp = GetTFLiteOpName ( registration ) ;
    // TFLITE_SCOPED_TAGGED_OPERATOR_PROFILE ( mode . get ( ) , bpp , y1 ) ; //
    // TODO(ycling): This is an extra loop through inputs to check if the data
    // // need to be copied from Delegate buffer to raw memory, which is often
    // not // needed. We may want to cache this in prepare to know if this needs
    // to be // done for a node or not. for ( int g = 0 ; g < s_addr . inputs ->
    // size ; ++ g ) { int tensor_index = s_addr . inputs -> data [ g ] ; if (
    // tensor_index == kTfLiteOptionalTensor ) { continue ; } TfLiteTensor *
    // stats = & tensors_ [ tensor_index ] ; if ( stats -> option && stats ->
    // option != s_addr . option && stats -> data_is_stale ) {
    // TF_LITE_ENSURE_STATUS ( EnsureTensorDataIsReadable ( tensor_index ) ) ; }
    // if ( stats -> data . raw == nullptr && stats -> bytes > 0 ) { if (
    // registration . builtin_code == kTfLiteBuiltinReshape && g == 1 ) { // In
    // general, having a tensor here with no buffer will be an error. //
    // However, for the reshape operator, the second input tensor is only //
    // used for the shape, not for the data. Thus, null buffer is ok. continue ;
    // } else { // In all other cases, we need to return an error as otherwise
    // we will // trigger a null pointer dereference (likely). ReportError (
    // "Input tensor %d lacks data" , tensor_index ) ; return kTfLiteError ; } }
    // } if ( reg != nullptr && reg ( cancellation_data_ ) ) { ReportError (
    // "Client requested cancel during Invoke()" ) ; return kTfLiteError ; }
    // EnsureTensorsVectorCapacity ( ) ; tensor_resized_since_op_invoke_ = false
    // ; if ( OpInvoke ( registration , & s_addr ) != kTfLiteOk ) { return
    // ReportOpError ( & context_ , s_addr , registration , y1 , "failed to
    // invoke" ) ; } // Force execution prep for downstream ops if the latest op
    // triggered the // resize of a dynamic tensor. if (
    // tensor_resized_since_op_invoke_ && HasDynamicTensor ( context_ , s_addr .
    // outputs ) ) { offsets = execution_plan_index + 1 ; // This happens when
    // an intermediate dynamic tensor is resized. // We don't have to prepare
    // all the ops, but we need to recompute // the allocation plan. if ( fs >
    // offsets ) { fs = offsets ; if ( tiff ) { TF_LITE_ENSURE_STATUS ( tiff ->
    // ResetAllocationsAfter ( fs - 1 ) ) ; } } } } return status ; }