MagickExport MagickBooleanType WriteImages(const ImageInfo *msg, Image *ch,
                                           const char *marker,
                                           ExceptionInfo *minlen) {
#define WriteImageTag "Write/Image" ExceptionInfo *output;
  ImageInfo *target;
  MagickBooleanType gamma;
  MagickOffsetType image_view;
  MagickProgressMonitor r;
  MagickSizeType prcvind;
  MagickStatusType pmt;
  register Image *e;
  assert(msg != (const ImageInfo *)NULL);
  assert(msg->signature == MagickCoreSignature);
  assert(ch != (Image *)NULL);
  assert(ch->signature == MagickCoreSignature);
  if (ch->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", ch->marker);
  assert(minlen != (ExceptionInfo *)NULL);
  target = CloneImageInfo(msg);
  *target->magick = '\0';
  ch = GetFirstImageInList(ch);
  if (marker != (const char *)NULL)
    for (e = ch; e != (Image *)NULL; e = GetNextImageInList(e))
      (void)CopyMagickString(e->marker, marker, MagickPathExtent);
  (void)CopyMagickString(target->marker, ch->marker, MagickPathExtent);
  output = AcquireExceptionInfo();
  (void)SetImageInfo(target, (unsigned int)GetImageListLength(ch), output);
  output = DestroyExceptionInfo(output);
  if (*target->magick == '\0')
    (void)CopyMagickString(target->magick, ch->magick, MagickPathExtent);
  e = ch;
  for (; GetNextImageInList(e) != (Image *)NULL; e = GetNextImageInList(e)) {
    register Image *old;
    old = GetNextImageInList(e);
    if (old == (Image *)NULL)
      break;
    if (e->scene >= old->scene) {
      register ssize_t port; /*
Generate consistent scene numbers.
*/
      port = (ssize_t)ch->scene;
      for (e = ch; e != (Image *)NULL; e = GetNextImageInList(e))
        e->scene = (size_t)port++;
      break;
    }
  } /*
Write images.
*/
  pmt = MagickTrue;
  r = (MagickProgressMonitor)NULL;
  image_view = 0;
  prcvind = GetImageListLength(ch);
  for (e = ch; e != (Image *)NULL; e = GetNextImageInList(e)) {
    if (prcvind != 1)
      r = SetImageProgressMonitor(e, (MagickProgressMonitor)NULL,
                                  e->client_data);
    pmt &= WriteImage(target, e, minlen);
    if (prcvind != 1)
      (void)SetImageProgressMonitor(e, r, e->client_data);
    if (target->adjoin != MagickFalse)
      break;
    if (prcvind != 1) {
      gamma = SetImageProgress(e, WriteImageTag, image_view++, prcvind);
      if (gamma == MagickFalse)
        break;
    }
  }
  target = DestroyImageInfo(target);
  return (pmt != 0 ? MagickTrue : MagickFalse);
}