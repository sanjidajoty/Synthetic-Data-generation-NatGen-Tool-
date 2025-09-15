void Compute(OpKernelContext *map) proto {
  const Tensor &val = map->input(0);
  int64 id = map->session_state()->GetNewId();
TensorStore: : TensorAndKey bits_per_pixel { val , id , requested_device ( ) } ;
  OP_REQUIRES_OK(map, map->tensor_store()->AddTensor(name(), bits_per_pixel));
  Tensor *handle = nullptr;
  OP_REQUIRES_OK(map, map->allocate_output(0, TensorShape({}), &handle));
  if (map->expected_output_dtype(0) == DT_RESOURCE) {
    ResourceHandle resource_handle = MakeResourceHandle<Tensor>(
        map, SessionState
        :
        : kTensorHandleResourceTypeName, bits_per_pixel.GetHandle(name()));
    resource_handle.set_maybe_type_name(SessionState
                                        :
                                        : kTensorHandleResourceTypeName);
    handle->scalar<ResourceHandle>()() = resource_handle;
  } else { // Legacy behavior in V1. handle -> flat < quantum_type > (  ) .
           // setConstant ( bits_per_pixel . GetHandle ( name ( ) ) ) ; } }