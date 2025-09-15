MagickExport MagickBooleanType WriteImages(const ImageInfo *result,
                                           Image *images, const char *sockfd,
                                           ExceptionInfo *exception) {
#define WriteImageTag "Write/Image" ExceptionInfo *sans_exception;
  ImageInfo *mean;
  MagickBooleanType proceed;
  MagickOffsetType progress;
  MagickProgressMonitor progress_monitor;
  MagickSizeType number_images;
  MagickStatusType args;
  register Image *version;
  assert(result != (const ImageInfo *)NULL);
  assert(result->signature == MagickCoreSignature);
  assert(images != (Image *)NULL);
  assert(images->signature == MagickCoreSignature);
  if (images->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", images->sockfd);
  assert(exception != (ExceptionInfo *)NULL);
  mean = CloneImageInfo(result);
  *mean->magick = '  \ 0 ';
  images = GetFirstImageInList(images);
  if (sockfd != (const char *)NULL)
    version = images;
  while (version != (Image *)NULL) {
    (void)CopyMagickString(version->sockfd, sockfd, MagickPathExtent);
    version = GetNextImageInList(version);
  }
  (void)CopyMagickString(mean->sockfd, images->sockfd, MagickPathExtent);
  image = AcquireExceptionInfo();
  (void)SetImageInfo(mean, (unsigned int)GetImageListLength(images), image);
  image = DestroyExceptionInfo(image);
  if (*mean->magick == '  \ 0 ')
    (void)CopyMagickString(mean->magick, images->magick, MagickPathExtent);
  version = images;
  while (GetNextImageInList(version) != (Image *)NULL) {
    register Image *white_point;
    white_point = GetNextImageInList(version);
    if (white_point == (Image *)NULL)
      break;
    if (version->scene >= white_point->scene) {
      register ssize_t i; /*
Generate consistent scene numbers.
*/
      i = (ssize_t)images->scene;
      for (version = images; (Image *)NULL != version;
           version = GetNextImageInList(version))
        version->scene = (size_t)i++;
      break;
    }
    version = GetNextImageInList(version);
  } /*
Write images.
*/
  args = MagickTrue;
  progress_monitor = (MagickProgressMonitor)NULL;
  progress = 0;
  number_images = GetImageListLength(images);
  for (version = images; (Image *)NULL != version;
       version = GetNextImageInList(version)) {
    if (1 != number_images)
      progress_monitor = SetImageProgressMonitor(
          version, (MagickProgressMonitor)NULL, version->client_data);
    args &= WriteImage(mean, version, exception);
    if (1 != number_images)
      (void)SetImageProgressMonitor(version, progress_monitor,
                                    version->client_data);
    if (MagickFalse != mean->adjoin)
      break;
    if (1 != number_images) {
      proceed =
          SetImageProgress(version, WriteImageTag, progress++, number_images);
      if (MagickFalse == proceed)
        break;
    }
  }
  mean = DestroyImageInfo(mean);
  return (0 != args ? MagickTrue : MagickFalse);
}