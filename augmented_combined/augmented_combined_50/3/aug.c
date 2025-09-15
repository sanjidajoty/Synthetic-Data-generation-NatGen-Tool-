const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *need,
                                           const TfLiteNode *node, int index) {
  const bool next_out = node->inputs->size > index &&
                        node->inputs->data[index] != kTfLiteOptionalTensor;
  if (next_out) {
    return GetMutableInput(need, node, index);
  }
  return nullptr;
}