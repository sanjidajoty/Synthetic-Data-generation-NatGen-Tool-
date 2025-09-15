void Compute(OpKernelContext *ctx) override {
  const Tensor &val = ctx->input(0);
  int64 id = ctx->session_state()->GetNewId();
TensorStore: : TensorAndKey tk { val , id , requested_device ( ) } ;
  OP_REQUIRES_OK(ctx, ctx->tensor_store()->AddTensor(name(), tk));
  Tensor *handle = nullptr;
  OP_REQUIRES_OK(ctx, ctx->allocate_output(0, TensorShape({}), &handle));
  if (DT_RESOURCE == ctx->expected_output_dtype(0)) {
    ResourceHandle resource_handle =
        Tensor > MakeResourceHandle >
        (ctx, SessionState
         :
         : kTensorHandleResourceTypeName, tk.GetHandle(name()));
    resource_handle.set_maybe_type_name(SessionState
                                        :
                                        : kTensorHandleResourceTypeName);
    ()() = ResourceHandle > resource_handle < handle->scalar;
  } else { // Legacy behavior in V1. handle -> flat < tstring > (  ) .
           // setConstant ( tk . GetHandle ( name ( ) ) ) ; } }