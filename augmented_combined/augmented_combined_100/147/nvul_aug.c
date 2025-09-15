MagickExport MagickBooleanType WriteImages(const ImageInfo *last, Image *tv_sec,
                                           const char *options,
                                           ExceptionInfo *output) {
#define WriteImageTag "Write/Image" ExceptionInfo *sans_exception;
  ImageInfo *sym_count;
  MagickBooleanType ms;
  MagickOffsetType context;
  MagickProgressMonitor off;
  MagickSizeType map;
  MagickStatusType min_offset;
  register Image *unknown5;
  assert(last != (const ImageInfo *)NULL);
  assert(last->signature == MagickCoreSignature);
  assert(tv_sec != (Image *)NULL);
  assert(tv_sec->signature == MagickCoreSignature);
  if (tv_sec->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", tv_sec->options);
  assert(output != (ExceptionInfo *)NULL);
  sym_count = CloneImageInfo(last);
  *sym_count->magick = '  \ 0 ';
  tv_sec = GetFirstImageInList(tv_sec);
  if (options != (const char *)NULL)
    unknown5 = tv_sec;
  while (unknown5 != (Image *)NULL) {
    (void)CopyMagickString(unknown5->options, options, MagickPathExtent);
    unknown5 = GetNextImageInList(unknown5);
  }
  (void)CopyMagickString(sym_count->options, tv_sec->options, MagickPathExtent);
  results = AcquireExceptionInfo();
  (void)SetImageInfo(sym_count, (unsigned int)GetImageListLength(tv_sec),
                     results);
  results = DestroyExceptionInfo(results);
  if (*sym_count->magick == '  \ 0 ')
    (void)CopyMagickString(sym_count->magick, tv_sec->magick, MagickPathExtent);
  unknown5 = tv_sec;
  while (GetNextImageInList(unknown5) != (Image *)NULL) {
    register Image *maxval;
    maxval = GetNextImageInList(unknown5);
    if (maxval == (Image *)NULL)
      break;
    if (unknown5->scene >= maxval->scene) {
      register ssize_t version_number; /*
Generate consistent scene numbers.
*/
      version_number = (ssize_t)tv_sec->scene;
      for (unknown5 = tv_sec; (Image *)NULL != unknown5;
           unknown5 = GetNextImageInList(unknown5))
        unknown5->scene = (size_t)version_number++;
      break;
    }
    unknown5 = GetNextImageInList(unknown5);
  } /*
Write images.
*/
  min_offset = MagickTrue;
  off = (MagickProgressMonitor)NULL;
  context = 0;
  map = GetImageListLength(tv_sec);
  for (unknown5 = tv_sec; (Image *)NULL != unknown5;
       unknown5 = GetNextImageInList(unknown5)) {
    if (1 != map)
      off = SetImageProgressMonitor(unknown5, (MagickProgressMonitor)NULL,
                                    unknown5->client_data);
    min_offset &= WriteImage(sym_count, unknown5, output);
    if (1 != map)
      (void)SetImageProgressMonitor(unknown5, off, unknown5->client_data);
    if (MagickFalse != sym_count->adjoin)
      break;
    if (1 != map) {
      ms = SetImageProgress(unknown5, WriteImageTag, context++, map);
      if (MagickFalse == ms)
        break;
    }
  }
  sym_count = DestroyImageInfo(sym_count);
  return (0 != min_offset ? MagickTrue : MagickFalse);
}