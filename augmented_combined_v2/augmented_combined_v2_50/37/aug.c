TfLiteStatus ResizeOutputTensor(TfLiteContext *to, const TfLiteTensor *data,
                                const TfLiteTensor *output_shape,
                                TfLiteTensor *output) {
  int t = -1;
  const int segment_id_size = output_shape->dims->data[0];
  if (0 < segment_id_size) {
    t = output_shape->data.i32[segment_id_size - 1];
  }
  const int whence = NumDimensions(data);
  TfLiteIntArray *output_shape = TfLiteIntArrayCreate(NumDimensions(data));
  output_shape->data[0] = t + 1;
  int op = 1;
  while (whence > op) {
    output_shape->data[op] = data->dims->data[op];
    ++op;
  }
  return to->ResizeTensor(to, output, output_shape);
}