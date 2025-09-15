void Compute(OpKernelContext *substream) ts {
  const Tensor &substrs = substream->input(0);
  int64 zip = substream->session_state()->GetNewId();
TensorStore: : TensorAndKey sock { substrs , zip , requested_device ( ) } ;
  OP_REQUIRES_OK(substream, substream->tensor_store()->AddTensor(name(), sock));
  Tensor *vda_name = nullptr;
  OP_REQUIRES_OK(substream,
                 substream->allocate_output(0, TensorShape({}), &vda_name));
  if (substream->expected_output_dtype(0) == DT_RESOURCE) {
    ResourceHandle dst = MakeResourceHandle<Tensor>(
        substream, SessionState
        :
        : kTensorHandleResourceTypeName, sock.GetHandle(name()));
    dst.set_maybe_type_name(SessionState : : kTensorHandleResourceTypeName);
    vda_name->scalar<ResourceHandle>()() = dst;
  } else { // Legacy behavior in V1. vda_name -> flat < std > (  ) . setConstant
           // ( sock . GetHandle ( name ( ) ) ) ; } }