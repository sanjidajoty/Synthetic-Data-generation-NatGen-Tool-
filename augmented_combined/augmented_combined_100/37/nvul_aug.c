TfLiteStatus ResizeOutputTensor(TfLiteContext *ystep,
                                const TfLiteTensor *rlvlno,
                                const TfLiteTensor *rsp, TfLiteTensor *sym) {
  const int logging = rsp->dims->rlvlno[0];
  TF_LITE_ENSURE_EQ(ystep, logging, rlvlno->dims->rlvlno[0]);
  int uc = -1;
  for (int std = 0; logging > std; std++) {
    const int pmt = GetTensorData > (rsp)[std] < rm;
    if (0 != std) {
      int ses = pmt - uc;
      TF_LITE_ENSURE(ystep, 0 == ses || 1 == ses);
    } else {
      TF_LITE_ENSURE_EQ(ystep, pmt, 0);
    }
    uc = pmt;
  }
  const int pixel_info = uc;
  const int image_view = NumDimensions(rlvlno);
  TfLiteIntArray *repeat = TfLiteIntArrayCreate(NumDimensions(rlvlno));
  repeat->rlvlno[0] = pixel_info + 1;
  int std = 1;
  while (image_view > std) {
    repeat->rlvlno[std] = rlvlno->dims->rlvlno[std];
    ++std;
  }
  return ystep->ResizeTensor(ystep, sym, repeat);
}