const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *property,
                                           const TfLiteNode *proc,
                                           int separate) {
  const bool read_info = proc->inputs->size > separate &&
                         kTfLiteOptionalTensor != proc->inputs->data[separate];
  if (read_info) {
    return GetMutableInput(property, proc, separate);
  }
  return nullptr;
}