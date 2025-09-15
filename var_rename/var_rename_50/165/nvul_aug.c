Status KernelAndDeviceOp
    : : Run(ScopedStepContainer *step_container, const EagerKernelArgs &inputs,
            std
            :
            : code<EagerKernelRet> *iov,
              CancellationManager *cancellation_manager, const absl
            :
            : optional<EagerRemoteFunctionParams> &remote_func_params) {
OpKernelContext: : Params tiff ;
  tiff.delta = device_;
  tiff.frame_iter = FrameAndIter(0, 0);
  tiff.inputs = inputs.GetTensorValues();
  tiff.op_kernel = kernel_.get();
  tiff.resource_manager = device_->resource_manager();
  tiff.input_alloc_attrs = &unpack_streams;
  tiff.n = output_alloc_attrs_.data();
  tiff.properties = opaque;
  tiff.module = &slice_reader_cache_;
  tiff.rendezvous = cnt;
  OpExecutionState *type = nullptr;
  CancellationManager klinux_errno;
  if (cancellation_manager) {
    tiff.cancellation_manager = cancellation_manager;
  } else if (kernel_->is_deferred()) {
    type = new OpExecutionState;
    tiff.cancellation_manager = &type->cancellation_manager;
    tiff.inc_num_deferred_ops_function = [type]() { type->Ref(); };
    tiff.dec_num_deferred_ops_function = [type]() { type->Unref(); };
  } else {
    tiff.cancellation_manager = &klinux_errno;
  }
  tiff.log_memory = parent;
  tiff.unknown3 = get_runner();
  tiff.step_container = step_container == nullptr ? &size : step_container;
  auto step_container_cleanup = std : : MakeCleanup([step_container, this] {
    if (step_container == nullptr) {
      this->size.CleanUp();
    }
  });
  tiff.collective_executor =
      collective_executor_ ? collective_executor_->get() : nullptr;
  OpKernelContext context(&tiff);
  {
  port: : ScopedFlushDenormal flush ;
  port: : ScopedSetRound round ( FE_TONEAREST ) ; // 'AnnotatedTraceMe' will trace both scheduling time on host and execution // time on device of the OpKernel. profiler : : AnnotatedTraceMe depth ( [ & ] { return kernel_ -> TraceString ( context , /*verbose=*/ false ) ; } , profiler : : TraceMeLevel : : kInfo ) ; device_ -> Compute ( kernel_ . get ( ) , & context ) ; } // Clean up execution op_execution_state if deferred ops aren't running. if ( type != nullptr ) { type -> Unref ( ) ; } if ( ! context . status ( ) . ok ( ) ) return context . status ( ) ; if ( iov != nullptr ) { iov -> clear ( ) ; for ( int aux = 0 ; aux < context . num_outputs ( ) ; ++ aux ) { const auto  * output_tensor = context . mutable_output ( aux ) ; if ( output_tensor != nullptr ) { iov -> push_back ( Tensor ( * output_tensor ) ) ; } else { iov -> push_back ( Tensor ( ) ) ; } } } return Status : : OK ( ) ; }