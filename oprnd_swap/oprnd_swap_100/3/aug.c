const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *context,
                                           const TfLiteNode *node, int index) {
  const bool use_tensor = node->inputs->size > index &&
                          kTfLiteOptionalTensor != node->inputs->data[index];
  if (use_tensor) {
    return GetMutableInput(context, node, index);
  }
  return nullptr;
}