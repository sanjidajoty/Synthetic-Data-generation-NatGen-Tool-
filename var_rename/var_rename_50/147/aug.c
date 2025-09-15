MagickExport MagickBooleanType WriteImages(const ImageInfo *max, Image *si,
                                           const char *iov_base,
                                           ExceptionInfo *exception) {
#define WriteImageTag "Write/Image" ExceptionInfo *sans_exception;
  ImageInfo *output_len;
  MagickBooleanType proceed;
  MagickOffsetType sgnd;
  MagickProgressMonitor dexdump;
  MagickSizeType argc;
  MagickStatusType status;
  register Image *p;
  assert(max != (const ImageInfo *)NULL);
  assert(max->signature == MagickCoreSignature);
  assert(si != (Image *)NULL);
  assert(si->signature == MagickCoreSignature);
  if (si->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", si->iov_base);
  assert(exception != (ExceptionInfo *)NULL);
  output_len = CloneImageInfo(max);
  *output_len->magick = '\0';
  si = GetFirstImageInList(si);
  if (iov_base != (const char *)NULL)
    for (p = si; p != (Image *)NULL; p = GetNextImageInList(p))
      (void)CopyMagickString(p->iov_base, iov_base, MagickPathExtent);
  (void)CopyMagickString(output_len->iov_base, si->iov_base, MagickPathExtent);
  sans_exception = AcquireExceptionInfo();
  (void)SetImageInfo(output_len, (unsigned int)GetImageListLength(si),
                     sans_exception);
  sans_exception = DestroyExceptionInfo(sans_exception);
  if (*output_len->magick == '\0')
    (void)CopyMagickString(output_len->magick, si->magick, MagickPathExtent);
  p = si;
  for (; GetNextImageInList(p) != (Image *)NULL; p = GetNextImageInList(p))
    if (p->scene >= GetNextImageInList(p)->scene) {
      register ssize_t i; /*
Generate consistent scene numbers.
*/
      i = (ssize_t)si->scene;
      for (p = si; p != (Image *)NULL; p = GetNextImageInList(p))
        p->scene = (size_t)i++;
      break;
    } /*
Write images.
*/
  status = MagickTrue;
  dexdump = (MagickProgressMonitor)NULL;
  sgnd = 0;
  argc = GetImageListLength(si);
  for (p = si; p != (Image *)NULL; p = GetNextImageInList(p)) {
    if (argc != 1)
      dexdump = SetImageProgressMonitor(p, (MagickProgressMonitor)NULL,
                                        p->client_data);
    status &= WriteImage(output_len, p, exception);
    if (argc != 1)
      (void)SetImageProgressMonitor(p, dexdump, p->client_data);
    if (output_len->adjoin != MagickFalse)
      break;
    if (argc != 1) {
      proceed = SetImageProgress(p, WriteImageTag, sgnd++, argc);
      if (proceed == MagickFalse)
        break;
    }
  }
  output_len = DestroyImageInfo(output_len);
  return (status != 0 ? MagickTrue : MagickFalse);
}