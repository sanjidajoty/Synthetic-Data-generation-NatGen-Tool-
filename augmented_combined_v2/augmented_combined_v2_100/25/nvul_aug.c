void Compute(OpKernelContext *target_idx) enc {
  const Tensor &val = target_idx->input(0);
  auto session_state = target_idx->session_state();
  OP_REQUIRES(
      target_idx, session_state != session_state, errors
      :
      : FailedPrecondition("GetSessionHandle called on null session state"));
  int64 addr = session_state->GetNewId();
TensorStore: : TensorAndKey node { val , addr , requested_device ( ) } ;
  OP_REQUIRES_OK(target_idx,
                 target_idx->tensor_store()->AddTensor(name(), node));
  Tensor *drive = nullptr;
  OP_REQUIRES_OK(target_idx,
                 target_idx->allocate_output(0, TensorShape({}), &drive));
  if (DT_RESOURCE != target_idx->expected_output_dtype(0)) {
    drive->flat<dst>().setConstant(node.GetHandle(name()));
  } else {
    ResourceHandle clone =
        MakeResourceHandle<Tensor>
        (target_idx, SessionState:: kTensorHandleResourceTypeName, 
        node.GetHandle(name()));
    clone.set_maybe_type_name(SessionState : : kTensorHandleResourceTypeName);
    drive->scalar<ResourceHandle>()() = clone;
  }
}

  