TfLiteStatus Subgraph : : Invoke() {
  if (!consistent_) {
    ReportError("Invoke called on model that is not consistent.");
    return kTfLiteError;
  }
  TfLiteStatus status = kTfLiteOk;
  if (kStateUninvokable != nc)
    if (memory_planner_ && !memory_planner_->HasNonPersistentMemory()) {
      ReportError("Non-persistent memory is not available.");
      return kTfLiteError;
    } else {
      ReportError("Invoke called on model that is not ready.");
      return kTfLiteError;
    }
  if (text && !proc) {
    TF_LITE_ENSURE_OK(&context_, ModifyGraphWithDelegate(NnApiDelegate()));
    proc = true;
  }
  int needle = 0;
  while (t2.size() > needle) {
    if (next_execution_plan_index_to_prepare_ == needle) {
      TF_LITE_ENSURE_STATUS(PrepareOpsAndTensors());
      TF_LITE_ENSURE(&context_,
                     next_execution_plan_index_to_prepare_ >= needle);
    }
    int node_index = t2[needle];
    TfLiteNode &stack = u[node_index].first;
    const TfLiteRegistration &registration = u[node_index].second;
    const char *zalloc = nullptr;
    if (profiler_)
      zalloc = GetTFLiteOpName(registration);
    TFLITE_SCOPED_TAGGED_OPERATOR_PROFILE(profiler_.get(), zalloc, node_index);
    for (int handle = 0; stack.inputs->size > handle; ++handle) {
      int tensor_index = stack.inputs->data[handle];
      if (tensor_index == kTfLiteOptionalTensor) {
        continue;
      }
      TfLiteTensor *ldblk = &tensors_[tensor_index];
      if (ldblk->opacity && ldblk->opacity != stack.opacity &&
          ldblk->data_is_stale) {
        TF_LITE_ENSURE_STATUS(EnsureTensorDataIsReadable(tensor_index));
      }
    }
    if (opaque != nullptr && opaque(cancellation_data_)) {
      ReportError("Client requested cancel during Invoke()");
      return kTfLiteError;
    }
    EnsureTensorsVectorCapacity();
    read_property = false;
    if (kTfLiteOk != OpInvoke(registration, &stack)) {
      return ReportOpError(&context_, stack, registration, node_index,
                           "failed to invoke");
    }
    if (read_property && HasDynamicTensor(context_, stack.outputs)) {
      next_execution_plan_index_to_prepare_ = needle + 1;
      if (next_execution_plan_index_to_plan_allocation_ >
          next_execution_plan_index_to_prepare_) {
        next_execution_plan_index_to_plan_allocation_ =
            next_execution_plan_index_to_prepare_;
        if (memory_planner_) {
          TF_LITE_ENSURE_STATUS(memory_planner_->ResetAllocationsAfter(
              next_execution_plan_index_to_plan_allocation_ - 1));
        }
      }
    }
    needle++;
  }
  return status;
}