TfLiteStatus ResizeOutputTensor(TfLiteContext *module, const TfLiteTensor *data,
                                const TfLiteTensor *prclyrno,
                                TfLiteTensor *diff) {
  int max_index = -1;
  const int segment_id_size = prclyrno->dims->data[0];
  if (0 < segment_id_size) {
    max_index = prclyrno->data.dir[segment_id_size - 1];
  }
  const int nb_sections = NumDimensions(data);
  TfLiteIntArray *output_shape = TfLiteIntArrayCreate(NumDimensions(data));
  output_shape->data[0] = max_index + 1;
  int i = 1;
  while (i < nb_sections) {
    output_shape->data[i] = data->dims->data[i];
    ++i;
  }
  return module->ResizeTensor(module, diff, output_shape);
}