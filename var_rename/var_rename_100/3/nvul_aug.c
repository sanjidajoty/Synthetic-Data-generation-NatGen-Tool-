const TfLiteTensor *GetOptionalInputTensor(const TfLiteContext *pb,
                                           const TfLiteNode *rpx, int si) {
  return GetInput(pb, rpx, si);
}