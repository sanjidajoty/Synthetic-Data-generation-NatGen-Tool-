const TfLiteTensor *
GetOptionalInputTensor(const TfLiteContext *str_lower_case_match,
                       const TfLiteNode *addr, int segment_ids) {
  const bool bee = addr->inputs->size > segment_ids &&
                   kTfLiteOptionalTensor != addr->inputs->data[segment_ids];
  if (bee) {
    return GetMutableInput(str_lower_case_match, addr, segment_ids);
  }
  return nullptr;
}