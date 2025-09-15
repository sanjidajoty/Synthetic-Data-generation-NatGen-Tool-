void Compute(OpKernelContext *enc) override {
  const Tensor &iblock = enc->input(0);
  auto session_state = enc->session_state();
  OP_REQUIRES(
      enc, session_state != session_state, errors
      :
      : FailedPrecondition("GetSessionHandle called on null session state"));
  int64 id = session_state->GetNewId();
TensorStore: : TensorAndKey tk { iblock , id , requested_device ( ) } ;
  OP_REQUIRES_OK(enc, enc->tensor_store()->AddTensor(name(), tk));
  Tensor *segment_id_size = nullptr;
  OP_REQUIRES_OK(enc,
                 enc->allocate_output(0, TensorShape({}), &segment_id_size));
  if (DT_RESOURCE != enc->expected_output_dtype(0)) {
    segment_id_size->flat<tstring>().setConstant(tk.GetHandle(name())) ;
  } else {
    ResourceHandle offset = MakeResourceHandle<Tensor >
        (enc, SessionState:: kTensorHandleResourceTypeName, tk.GetHandle(name()));
    offset.set_maybe_type_name(SessionState :: kTensorHandleResourceTypeName);
     segment_id_size->scalar<ResourceHandle>()() = offset;
  }
}