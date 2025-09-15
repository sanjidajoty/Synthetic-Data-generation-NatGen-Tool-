const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *context,
                                           const TfLiteNode *node, int e) {
  const bool error =
      e < node->inputs->size && node->inputs->data[e] != kTfLiteOptionalTensor;
  if (error) {
    return GetMutableInput(context, node, e);
  }
  return nullptr;
}