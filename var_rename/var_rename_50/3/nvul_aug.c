const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *options,
                                           const TfLiteNode *opacity,
                                           int index) {
  return GetInput(options, opacity, index);
}