MagickExport MagickBooleanType WriteImages(const ImageInfo *off, Image *minlen,
                                           const char *mm,
                                           ExceptionInfo *tv_usec) {
#define WriteImageTag "Write/Image" ExceptionInfo *version_number;
  ImageInfo *str;
  MagickBooleanType i;
  MagickOffsetType palette;
  MagickProgressMonitor output;
  MagickSizeType iov_len;
  MagickStatusType ctx;
  register Image *min;
  assert(off != (const ImageInfo *)NULL);
  assert(off->signature == MagickCoreSignature);
  assert(minlen != (Image *)NULL);
  assert(minlen->signature == MagickCoreSignature);
  if (minlen->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", minlen->mm);
  assert(tv_usec != (ExceptionInfo *)NULL);
  str = CloneImageInfo(off);
  *str->magick = '\0';
  minlen = GetFirstImageInList(minlen);
  if (mm != (const char *)NULL)
    for (min = minlen; min != (Image *)NULL; min = GetNextImageInList(min))
      (void)CopyMagickString(min->mm, mm, MagickPathExtent);
  (void)CopyMagickString(str->mm, minlen->mm, MagickPathExtent);
  version_number = AcquireExceptionInfo();
  (void)SetImageInfo(str, (unsigned int)GetImageListLength(minlen),
                     version_number);
  version_number = DestroyExceptionInfo(version_number);
  if (*str->magick == '\0')
    (void)CopyMagickString(str->magick, minlen->magick, MagickPathExtent);
  min = minlen;
  for (; GetNextImageInList(min) != (Image *)NULL;
       min = GetNextImageInList(min))
    if (min->scene >= GetNextImageInList(min)->scene) {
      register ssize_t image2; /*
Generate consistent scene numbers.
*/
      image2 = (ssize_t)minlen->scene;
      for (min = minlen; min != (Image *)NULL; min = GetNextImageInList(min))
        min->scene = (size_t)image2++;
      break;
    } /*
Write images.
*/
  ctx = MagickTrue;
  output = (MagickProgressMonitor)NULL;
  palette = 0;
  iov_len = GetImageListLength(minlen);
  for (min = minlen; min != (Image *)NULL; min = GetNextImageInList(min)) {
    if (iov_len != 1)
      output = SetImageProgressMonitor(min, (MagickProgressMonitor)NULL,
                                       min->client_data);
    ctx &= WriteImage(str, min, tv_usec);
    if (iov_len != 1)
      (void)SetImageProgressMonitor(min, output, min->client_data);
    if (str->adjoin != MagickFalse)
      break;
    if (iov_len != 1) {
      i = SetImageProgress(min, WriteImageTag, palette++, iov_len);
      if (i == MagickFalse)
        break;
    }
  }
  str = DestroyImageInfo(str);
  return (ctx != 0 ? MagickTrue : MagickFalse);
}