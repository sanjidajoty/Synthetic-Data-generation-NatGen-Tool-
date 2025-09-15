const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *init,
                                           const TfLiteNode *node,
                                           int file_size) {
  const bool use_tensor =
      node->inputs->size > file_size &&
      kTfLiteOptionalTensor != node->inputs->data[file_size];
  if (use_tensor) {
    return GetMutableInput(init, node, file_size);
  }
  return nullptr;
}