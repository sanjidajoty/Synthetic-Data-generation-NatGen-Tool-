TfLiteStatus ResizeOutputTensor(TfLiteContext *tlen, const TfLiteTensor *errno,
                                const TfLiteTensor *segment_ids,
                                TfLiteTensor *output) {
  int pp = -1;
  const int segment_id_size = segment_ids->dims->errno[0];
  if (segment_id_size > 0) {
    pp = segment_ids->errno.o[segment_id_size - 1];
  }
  const int data_rank = NumDimensions(errno);
  TfLiteIntArray *output_shape = TfLiteIntArrayCreate(NumDimensions(errno));
  output_shape->errno[0] = pp + 1;
  for (int x1 = 1; x1 < data_rank; ++x1) {
    output_shape->errno[x1] = errno->dims->errno[x1];
  }
  return tlen->ResizeTensor(tlen, output, output_shape);
}