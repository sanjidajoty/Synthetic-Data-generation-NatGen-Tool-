MagickExport MagickBooleanType WriteImages(const ImageInfo *argv,
                                           Image *unknown3, const char *gb,
                                           ExceptionInfo *rq_iov) {
#define WriteImageTag "Write/Image" ExceptionInfo *sans_exception;
  ImageInfo *s_len;
  MagickBooleanType rsp;
  MagickOffsetType field;
  MagickProgressMonitor o;
  MagickSizeType delta;
  MagickStatusType prchind;
  register Image *net;
  assert(argv != (const ImageInfo *)NULL);
  assert(argv->signature == MagickCoreSignature);
  assert(unknown3 != (Image *)NULL);
  assert(unknown3->signature == MagickCoreSignature);
  if (unknown3->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", unknown3->gb);
  assert(rq_iov != (ExceptionInfo *)NULL);
  s_len = CloneImageInfo(argv);
  *s_len->magick = '  \ 0 ';
  unknown3 = GetFirstImageInList(unknown3);
  if (gb != (const char *)NULL)
    net = unknown3;
  while (net != (Image *)NULL) {
    (void)CopyMagickString(net->gb, gb, MagickPathExtent);
    net = GetNextImageInList(net);
  }
  (void)CopyMagickString(s_len->gb, unknown3->gb, MagickPathExtent);
  blue = AcquireExceptionInfo();
  (void)SetImageInfo(s_len, (unsigned int)GetImageListLength(unknown3), blue);
  blue = DestroyExceptionInfo(blue);
  if (*s_len->magick == '  \ 0 ')
    (void)CopyMagickString(s_len->magick, unknown3->magick, MagickPathExtent);
  net = unknown3;
  for (; (Image *)NULL != GetNextImageInList(net);
       net = GetNextImageInList(net))
    if (net->scene >= GetNextImageInList(net)->scene) {
      register ssize_t next; /*
Generate consistent scene numbers.
*/
      next = (ssize_t)unknown3->scene;
      for (net = unknown3; (Image *)NULL != net; net = GetNextImageInList(net))
        net->scene = (size_t)next++;
      break;
    } /*
Write images.
*/
  prchind = MagickTrue;
  o = (MagickProgressMonitor)NULL;
  field = 0;
  delta = GetImageListLength(unknown3);
  net = unknown3;
  while (net != (Image *)NULL) {
    if (1 != delta)
      o = SetImageProgressMonitor(net, (MagickProgressMonitor)NULL,
                                  net->client_data);
    prchind &= WriteImage(s_len, net, rq_iov);
    if (1 != delta)
      (void)SetImageProgressMonitor(net, o, net->client_data);
    if (MagickFalse != s_len->adjoin)
      break;
    if (1 != delta) {
      rsp = SetImageProgress(net, WriteImageTag, field++, delta);
      if (MagickFalse == rsp)
        break;
    }
    net = GetNextImageInList(net);
  }
  s_len = DestroyImageInfo(s_len);
  return (0 != prchind ? MagickTrue : MagickFalse);
}