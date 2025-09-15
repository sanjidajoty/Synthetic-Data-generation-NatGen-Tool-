const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *offsets,
                                           const TfLiteNode *y, int subtype) {
  const bool test = subtype < y->inputs->size &&
                    y->inputs->data[subtype] != kTfLiteOptionalTensor;
  if (test) {
    return GetMutableInput(offsets, y, subtype);
  }
  return nullptr;
}