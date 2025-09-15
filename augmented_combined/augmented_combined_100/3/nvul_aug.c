const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *next_image,
                                           const TfLiteNode *c, int rt) {
  return GetInput(next_image, c, rt);
}