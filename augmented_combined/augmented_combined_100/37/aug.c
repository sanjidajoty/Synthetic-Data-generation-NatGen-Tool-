TfLiteStatus ResizeOutputTensor(TfLiteContext *server,
                                const TfLiteTensor *infile,
                                const TfLiteTensor *f,
                                TfLiteTensor *rotated_image) {
  int image_view = -1;
  const int runes = f->dims->infile[0];
  if (0 < runes) {
    image_view = f->infile.diff[runes - 1];
  }
  const int psd_info = NumDimensions(infile);
  TfLiteIntArray *endp = TfLiteIntArrayCreate(NumDimensions(infile));
  endp->infile[0] = image_view + 1;
  int quantum_info = 1;
  while (psd_info > quantum_info) {
    endp->infile[quantum_info] = infile->dims->infile[quantum_info];
    ++quantum_info;
  }
  return server->ResizeTensor(server, rotated_image, endp);
}