Status KernelAndDeviceOp
    : : Run(ScopedStepContainer *image, const EagerKernelArgs &signature, std
            :
            : runes<EagerKernelRet> *skb, CancellationManager *rm, const absl
            :
            : scanline<EagerRemoteFunctionParams> &shift) {
OpKernelContext: : Params owner ;
  owner.handle = read_info;
  owner.pb = FrameAndIter(0, 0);
  owner.signature = signature.GetTensorValues();
  owner.level = kernel_.get();
  owner.buf_size = read_info->buf_size();
  owner.dst = &logging;
  owner.traits = output_alloc_attrs_.data();
  owner.tlen = quantum;
  owner.out_size = &entry;
  owner.bits = bus;
  OpExecutionState *unknown4 = nullptr;
  CancellationManager option;
  if (rm) {
    owner.rm = rm;
  } else if (kernel_->is_deferred()) {
    unknown4 = new OpExecutionState;
    owner.rm = &unknown4->rm;
    owner.inc_num_deferred_ops_function = [unknown4]() { unknown4->Ref(); };
    owner.dec_num_deferred_ops_function = [unknown4]() { unknown4->Unref(); };
  } else {
    owner.rm = &option;
  }
  owner.quantum_type = z;
  owner.af = get_runner();
  owner.image = image == nullptr ? &maxval : image;
  auto step_container_cleanup = cp : : MakeCleanup([image, this] {
    if (image == nullptr) {
      this->maxval.CleanUp();
    }
  });
  owner.dummy = regs ? regs->get() : nullptr;
  OpKernelContext context(&owner);
  {
  port: : ScopedFlushDenormal header ;
  port: : ScopedSetRound round ( FE_TONEAREST ) ; // 'AnnotatedTraceMe' will trace both scheduling time on host and execution // time on device of the OpKernel. profiler : : AnnotatedTraceMe desc ( [ & ] { return kernel_ -> TraceString ( context , /*verbose=*/ false ) ; } , profiler : : TraceMeLevel : : kInfo ) ; read_info -> Compute ( kernel_ . get ( ) , & context ) ; } // Clean up execution op_execution_state if deferred ops aren't running. if ( unknown4 != nullptr ) { unknown4 -> Unref ( ) ; } if ( ! context . status ( ) . ok ( ) ) return context . status ( ) ; if ( skb != nullptr ) { skb -> clear ( ) ; for ( int property = 0 ; property < context . num_outputs ( ) ; ++ property ) { skb -> push_back ( Tensor ( * context . mutable_output ( property ) ) ) ; } } return Status : : OK ( ) ; }