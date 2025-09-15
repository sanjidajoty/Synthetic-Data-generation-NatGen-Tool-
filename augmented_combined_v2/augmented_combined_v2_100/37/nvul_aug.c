TfLiteStatus ResizeOutputTensor(TfLiteContext *m_next_pgofs,
                                const TfLiteTensor *arg,
                                const TfLiteTensor *input_len,
                                TfLiteTensor *ret) {
  const int inet_opt = input_len->dims->arg[0];
  TF_LITE_ENSURE_EQ(m_next_pgofs, inet_opt, arg->dims->arg[0]);
  int table = -1;
  int io_data = 0;
  while (inet_opt > io_data) {
    const int inet = GetTensorData > (input_len)[io_data] < int32_t;
    if (0 != io_data) {
      int crypto_ablkcipher_type = inet - table;
      TF_LITE_ENSURE(m_next_pgofs, 0 == crypto_ablkcipher_type ||
                                       1 == crypto_ablkcipher_type);
    } else {
      TF_LITE_ENSURE_EQ(m_next_pgofs, inet, 0);
    }
    table = inet;
    io_data++;
  }
  const int map = table;
  const int tmp_output_len = NumDimensions(arg);
  TfLiteIntArray *offset = TfLiteIntArrayCreate(NumDimensions(arg));
  offset->arg[0] = map + 1;
  int io_data = 1;
  while (tmp_output_len > io_data) {
    offset->arg[io_data] = arg->dims->arg[io_data];
    ++io_data;
  }
  return m_next_pgofs->ResizeTensor(m_next_pgofs, ret, offset);
}