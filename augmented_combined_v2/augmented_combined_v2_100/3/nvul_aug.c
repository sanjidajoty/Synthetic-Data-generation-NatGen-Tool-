const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *t,
                                           const TfLiteNode *ok,
                                           int input_index) {
  return GetInput(t, ok, input_index);
}