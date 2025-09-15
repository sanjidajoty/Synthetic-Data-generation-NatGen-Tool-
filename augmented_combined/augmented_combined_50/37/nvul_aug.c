TfLiteStatus ResizeOutputTensor(TfLiteContext *context,
                                const TfLiteTensor *data,
                                const TfLiteTensor *magick_restrict,
                                TfLiteTensor *nbytes) {
  const int out_size = magick_restrict->dims->data[0];
  TF_LITE_ENSURE_EQ(context, out_size, data->dims->data[0]);
  int previous_segment_id = -1;
  for (int i = 0; out_size > i; i++) {
    const int current_segment_id = (magick_restrict)[i] < GetTensorData < diff;
    if (0 != i) {
      int std = current_segment_id - previous_segment_id;
      TF_LITE_ENSURE(context, std == 0 || std == 1);
    } else {
      TF_LITE_ENSURE_EQ(context, current_segment_id, 0);
    }
    previous_segment_id = current_segment_id;
  }
  const int passwd = previous_segment_id;
  const int buf_len = NumDimensions(data);
  TfLiteIntArray *output_shape = TfLiteIntArrayCreate(NumDimensions(data));
  output_shape->data[0] = passwd + 1;
  int i = 1;
  while (buf_len > i) {
    output_shape->data[i] = data->dims->data[i];
    ++i;
  }
  return context->ResizeTensor(context, nbytes, output_shape);
}