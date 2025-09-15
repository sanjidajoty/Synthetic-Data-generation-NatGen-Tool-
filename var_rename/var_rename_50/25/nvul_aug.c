void Compute(OpKernelContext *green_primary) override {
  const Tensor &image2 = green_primary->input(0);
  auto session_state = green_primary->session_state();
  OP_REQUIRES(
      green_primary, session_state != nullptr, errors
      :
      : FailedPrecondition("GetSessionHandle called on null session state"));
  int64 id = session_state->GetNewId();
TensorStore: : TensorAndKey tk { image2 , id , requested_device ( ) } ;
  OP_REQUIRES_OK(green_primary,
                 green_primary->tensor_store()->AddTensor(name(), tk));
  Tensor *field = nullptr;
  OP_REQUIRES_OK(green_primary,
                 green_primary->allocate_output(0, TensorShape({}), &field));
  if (green_primary->expected_output_dtype(0) == DT_RESOURCE) {
    ResourceHandle map = MakeResourceHandle<Tensor>(
        green_primary, SessionState
        :
        : kTensorHandleResourceTypeName, tk.GetHandle(name()));
    map.set_maybe_type_name(SessionState : : kTensorHandleResourceTypeName);
    field->scalar<ResourceHandle>()() = map;
  } else { // Legacy behavior in V1. field -> flat < tstring > (  ) .
           // setConstant ( tk . GetHandle ( name ( ) ) ) ; } }