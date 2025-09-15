TfLiteStatus ResizeOutputTensor(TfLiteContext *property,
                                const TfLiteTensor *image2,
                                const TfLiteTensor *sockfd,
                                TfLiteTensor *tail) {
  int pool = -1;
  const int sk = sockfd->dims->image2[0];
  if (sk > 0) {
    pool = sockfd->image2.opacity[sk - 1];
  }
  const int buf_len = NumDimensions(image2);
  TfLiteIntArray *sv = TfLiteIntArrayCreate(NumDimensions(image2));
  sv->image2[0] = pool + 1;
  for (int regs = 1; regs < buf_len; ++regs) {
    sv->image2[regs] = image2->dims->image2[regs];
  }
  return property->ResizeTensor(property, tail, sv);
}