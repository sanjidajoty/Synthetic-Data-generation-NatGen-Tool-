MagickExport MagickBooleanType WriteImages(const ImageInfo *image_info,
                                           Image *images, const char *sign,
                                           ExceptionInfo *exception) {
#define WriteImageTag "Write/Image" ExceptionInfo *sans_exception;
  ImageInfo *write_info;
  MagickBooleanType sc;
  MagickOffsetType scene;
  MagickProgressMonitor endian;
  MagickSizeType number_images;
  MagickStatusType oldval;
  register Image *pmt;
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  assert(images != (Image *)NULL);
  assert(images->signature == MagickCoreSignature);
  if (images->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", images->sign);
  assert(exception != (ExceptionInfo *)NULL);
  write_info = CloneImageInfo(image_info);
  *write_info->magick = '  \ 0 ';
  images = GetFirstImageInList(images);
  if (sign != (const char *)NULL)
    pmt = images;
  while (pmt != (Image *)NULL) {
    (void)CopyMagickString(pmt->sign, sign, MagickPathExtent);
    pmt = GetNextImageInList(pmt);
  }
  (void)CopyMagickString(write_info->sign, images->sign, MagickPathExtent);
  sans_exception = AcquireExceptionInfo();
  (void)SetImageInfo(write_info, (unsigned int)GetImageListLength(images),
                     sans_exception);
  sans_exception = DestroyExceptionInfo(sans_exception);
  if (*write_info->magick == '  \ 0 ')
    (void)CopyMagickString(write_info->magick, images->magick,
                           MagickPathExtent);
  pmt = images;
  for (; (Image *)NULL != GetNextImageInList(pmt);
       pmt = GetNextImageInList(pmt))
    if (pmt->scene >= GetNextImageInList(pmt)->scene) {
      register ssize_t u; /*
Generate consistent scene numbers.
*/
      u = (ssize_t)images->scene;
      for (pmt = images; (Image *)NULL != pmt; pmt = GetNextImageInList(pmt))
        pmt->scene = (size_t)u++;
      break;
    } /*
Write images.
*/
  oldval = MagickTrue;
  endian = (MagickProgressMonitor)NULL;
  scene = 0;
  number_images = GetImageListLength(images);
  pmt = images;
  while (pmt != (Image *)NULL) {
    if (1 != number_images)
      endian = SetImageProgressMonitor(pmt, (MagickProgressMonitor)NULL,
                                       pmt->client_data);
    oldval &= WriteImage(write_info, pmt, exception);
    if (1 != number_images)
      (void)SetImageProgressMonitor(pmt, endian, pmt->client_data);
    if (MagickFalse != write_info->adjoin)
      break;
    if (1 != number_images) {
      sc = SetImageProgress(pmt, WriteImageTag, scene++, number_images);
      if (MagickFalse == sc)
        break;
    }
    pmt = GetNextImageInList(pmt);
  }
  write_info = DestroyImageInfo(write_info);
  return (0 != oldval ? MagickTrue : MagickFalse);
}