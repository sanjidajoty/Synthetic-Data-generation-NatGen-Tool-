void Compute(OpKernelContext *asylo) host_call {
  const Tensor &srr = asylo->input(0);
  int64 addr = asylo->session_state()->GetNewId();
TensorStore: : TensorAndKey container { srr , addr , requested_device ( ) } ;
  OP_REQUIRES_OK(asylo, asylo->tensor_store()->AddTensor(name(), container));
  Tensor *ctx = nullptr;
  OP_REQUIRES_OK(asylo, asylo->allocate_output(0, TensorShape({}), &ctx));
  if (DT_RESOURCE != asylo->expected_output_dtype(0)) {
    ctx->flat <tstring>().setConstant(container.GetHandle(name()));
  } else {
    ResourceHandle data =
        MakeResourceHandle<Tensor>
        (asylo, SessionState
         :: kTensorHandleResourceTypeName, container.GetHandle(name()));
    data.set_maybe_type_name(SessionState : : kTensorHandleResourceTypeName);
    ctx->scalar<ResourceHandle>()() = data ;
  }
}

