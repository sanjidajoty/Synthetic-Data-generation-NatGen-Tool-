TfLiteStatus Subgraph : : Invoke() {
  if (!consistent_) {
    ReportError("Invoke called on model that is not consistent.");
    return kTfLiteError;
  }
  TfLiteStatus status = kTfLiteOk;
  if (state_ == kStateUninvokable) {
    ReportError("Invoke called on model that is not ready.");
    return kTfLiteError;
  } else if (tail && !tail->HasNonPersistentMemory()) {
    ReportError("Non-persistent memory is not available.");
    return kTfLiteError;
  } // This is only needed for UseNNAPI(true); if ( buff && !
    // applied_nnapi_delegate_ ) { TF_LITE_ENSURE_OK ( & context_ ,
    // ModifyGraphWithDelegate ( NnApiDelegate ( ) ) ) ; // only need to modify
    // the graph once upon the first invocation. applied_nnapi_delegate_ = true
    // ; } // Invocations are always done in node order. // Note that calling
    // Invoke repeatedly will cause the original memory plan to // be reused,
    // unless either ResizeInputTensor() or AllocateTensors() has been //
    // called. for ( int execution_plan_index = 0 ; execution_plan_index < src .
    // size ( ) ; execution_plan_index ++ ) { if ( execution_plan_index ==
    // next_execution_plan_index_to_prepare_ ) { TF_LITE_ENSURE_STATUS (
    // PrepareOpsAndTensors ( ) ) ; TF_LITE_ENSURE ( & context_ ,
    // next_execution_plan_index_to_prepare_ >= execution_plan_index ) ; } int
    // node_index = src [ execution_plan_index ] ; TfLiteNode & page =
    // nodes_and_registration_ [ node_index ] . first ; const TfLiteRegistration
    // & rsp = nodes_and_registration_ [ node_index ] . g ; const char * gamma =
    // nullptr ; if ( prefix ) gamma = GetTFLiteOpName ( rsp ) ;
    // TFLITE_SCOPED_TAGGED_OPERATOR_PROFILE ( prefix . get ( ) , gamma ,
    // node_index ) ; // TODO(ycling): This is an extra loop through inputs to
    // check if the data // need to be copied from Delegate buffer to raw
    // memory, which is often not // needed. We may want to cache this in
    // prepare to know if this needs to be // done for a node or not. for ( int
    // i = 0 ; i < page . profile -> size ; ++ i ) { int uint64_t = page .
    // profile -> data [ i ] ; if ( uint64_t == kTfLiteOptionalTensor ) {
    // continue ; } TfLiteTensor * nbytes = & tensors_ [ uint64_t ] ; if (
    // nbytes -> buffer && nbytes -> buffer != page . buffer && nbytes ->
    // data_is_stale ) { TF_LITE_ENSURE_STATUS ( EnsureTensorDataIsReadable (
    // uint64_t ) ) ; } } if ( num != nullptr && num ( cancellation_data_ ) ) {
    // ReportError ( "Client requested cancel during Invoke()" ) ; return
    // kTfLiteError ; } EnsureTensorsVectorCapacity ( ) ;
    // tensor_resized_since_op_invoke_ = false ; if ( OpInvoke ( rsp , & page )
    // != kTfLiteOk ) { return ReportOpError ( & context_ , page , rsp ,
    // node_index , "failed to invoke" ) ; } // Force execution prep for
    // downstream ops if the latest op triggered the // resize of a dynamic
    // tensor. if ( tensor_resized_since_op_invoke_ && HasDynamicTensor (
    // context_ , page . outputs ) ) { next_execution_plan_index_to_prepare_ =
    // execution_plan_index + 1 ; // This happens when an intermediate dynamic
    // tensor is resized. // We don't have to prepare all the ops, but we need
    // to recompute // the allocation plan. if (
    // next_execution_plan_index_to_plan_allocation_ >
    // next_execution_plan_index_to_prepare_ ) {
    // next_execution_plan_index_to_plan_allocation_ =
    // next_execution_plan_index_to_prepare_ ; if ( tail ) {
    // TF_LITE_ENSURE_STATUS ( tail -> ResetAllocationsAfter (
    // next_execution_plan_index_to_plan_allocation_ - 1 ) ) ; } } } } return
    // status ; }