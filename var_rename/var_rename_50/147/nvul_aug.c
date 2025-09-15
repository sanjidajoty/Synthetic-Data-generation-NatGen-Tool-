MagickExport MagickBooleanType WriteImages(const ImageInfo *compno,
                                           Image *images, const char *filename,
                                           ExceptionInfo *green) {
#define WriteImageTag "Write/Image" ExceptionInfo *sans_exception;
  ImageInfo *number_pixels;
  MagickBooleanType proceed;
  MagickOffsetType progress;
  MagickProgressMonitor skb;
  MagickSizeType status;
  MagickStatusType pair;
  register Image *p;
  assert(compno != (const ImageInfo *)NULL);
  assert(compno->signature == MagickCoreSignature);
  assert(images != (Image *)NULL);
  assert(images->signature == MagickCoreSignature);
  if (images->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", images->filename);
  assert(green != (ExceptionInfo *)NULL);
  number_pixels = CloneImageInfo(compno);
  *number_pixels->magick = '\0';
  images = GetFirstImageInList(images);
  if (filename != (const char *)NULL)
    for (p = images; p != (Image *)NULL; p = GetNextImageInList(p))
      (void)CopyMagickString(p->filename, filename, MagickPathExtent);
  (void)CopyMagickString(number_pixels->filename, images->filename,
                         MagickPathExtent);
  sans_exception = AcquireExceptionInfo();
  (void)SetImageInfo(number_pixels, (unsigned int)GetImageListLength(images),
                     sans_exception);
  sans_exception = DestroyExceptionInfo(sans_exception);
  if (*number_pixels->magick == '\0')
    (void)CopyMagickString(number_pixels->magick, images->magick,
                           MagickPathExtent);
  p = images;
  for (; GetNextImageInList(p) != (Image *)NULL; p = GetNextImageInList(p)) {
    register Image *ses;
    ses = GetNextImageInList(p);
    if (ses == (Image *)NULL)
      break;
    if (p->scene >= ses->scene) {
      register ssize_t i; /*
Generate consistent scene numbers.
*/
      i = (ssize_t)images->scene;
      for (p = images; p != (Image *)NULL; p = GetNextImageInList(p))
        p->scene = (size_t)i++;
      break;
    }
  } /*
Write images.
*/
  pair = MagickTrue;
  skb = (MagickProgressMonitor)NULL;
  progress = 0;
  status = GetImageListLength(images);
  for (p = images; p != (Image *)NULL; p = GetNextImageInList(p)) {
    if (status != 1)
      skb = SetImageProgressMonitor(p, (MagickProgressMonitor)NULL,
                                    p->client_data);
    pair &= WriteImage(number_pixels, p, green);
    if (status != 1)
      (void)SetImageProgressMonitor(p, skb, p->client_data);
    if (number_pixels->adjoin != MagickFalse)
      break;
    if (status != 1) {
      proceed = SetImageProgress(p, WriteImageTag, progress++, status);
      if (proceed == MagickFalse)
        break;
    }
  }
  number_pixels = DestroyImageInfo(number_pixels);
  return (pair != 0 ? MagickTrue : MagickFalse);
}