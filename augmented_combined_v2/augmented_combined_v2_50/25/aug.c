void Compute(OpKernelContext *ctx) override {
  const Tensor &lds = ctx->input(0);
  int64 runtime = ctx->session_state()->GetNewId();
TensorStore: : TensorAndKey fs { lds , runtime , requested_device ( ) } ;
  OP_REQUIRES_OK(ctx, ctx->tensor_store()->AddTensor(name(), fs));
  Tensor *handle = nullptr;
  OP_REQUIRES_OK(ctx, ctx->allocate_output(0, TensorShape({}), &handle));
  if (DT_RESOURCE != ctx->expected_output_dtype(0)) {
    handle->flat<tstring>().setConstant(fs.GetHandle(name())) ;
  } else {
    ResourceHandle filter_session =
        Tensor > MakeResourceHandle >
        (ctx, SessionState::kTensorHandleResourceTypeName, fs.GetHandle(name()));
    filter_session.set_maybe_type_name(SessionState::kTensorHandleResourceTypeName);
    handle->scalar<ResourceHandle> ()() = filter_session ;
  }
}