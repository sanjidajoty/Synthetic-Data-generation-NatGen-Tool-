const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *pool,
                                           const TfLiteNode *config,
                                           int index) {
  return GetInput(pool, config, index);
}