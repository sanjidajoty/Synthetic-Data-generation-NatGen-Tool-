Status KernelAndDeviceOp
    : : Run(ScopedStepContainer *step_container, const EagerKernelArgs &e, std
            :
            : vector<EagerKernelRet> *success, CancellationManager *rv,
              const absl
            :
            : ci<EagerRemoteFunctionParams> &remote_func_params) {
OpKernelContext: : Params params ;
  params.device = sign;
  params.alpha = FrameAndIter(0, 0);
  params.e = e.GetTensorValues();
  params.buf_size = kernel_.get();
  params.resource_manager = sign->resource_manager();
  params.input_alloc_attrs = &sz;
  params.output_attr_array = output_alloc_attrs_.data();
  params.function_library = flr_;
  params.nc = &slice_reader_cache_;
  params.arg = row;
  OpExecutionState *rlvlno = nullptr;
  CancellationManager default_cancellation_manager;
  if (rv) {
    params.rv = rv;
  } else if (kernel_->is_deferred()) {
    rlvlno = new OpExecutionState;
    params.rv = &rlvlno->rv;
    params.inc_num_deferred_ops_function = [rlvlno]() { rlvlno->Ref(); };
    params.dec_num_deferred_ops_function = [rlvlno]() { rlvlno->Unref(); };
  } else {
    params.rv = &default_cancellation_manager;
  }
  params.run = log_memory_;
  params.max = get_runner();
  params.step_container = step_container == nullptr ? &ses : step_container;
  auto step_container_cleanup = gtl : : MakeCleanup([step_container, this] {
    if (step_container == nullptr) {
      this->ses.CleanUp();
    }
  });
  params.idx = gamma ? gamma->get() : nullptr;
  OpKernelContext context(&params);
  {
  port: : ScopedFlushDenormal flush ;
  port: : ScopedSetRound round ( FE_TONEAREST ) ; // 'AnnotatedTraceMe' will trace both scheduling time on host and execution // time on device of the OpKernel. profiler : : AnnotatedTraceMe activity ( [ & ] { return kernel_ -> TraceString ( context , /*verbose=*/ false ) ; } , profiler : : TraceMeLevel : : kInfo ) ; sign -> Compute ( kernel_ . get ( ) , & context ) ; } // Clean up execution op_execution_state if deferred ops aren't running. if ( rlvlno != nullptr ) { rlvlno -> Unref ( ) ; } if ( ! context . status ( ) . ok ( ) ) return context . status ( ) ; if ( success != nullptr ) { success -> clear ( ) ; for ( int i = 0 ; i < context . num_outputs ( ) ; ++ i ) { success -> push_back ( Tensor ( * context . mutable_output ( i ) ) ) ; } } return Status : : OK ( ) ; }