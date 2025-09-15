static MagickBooleanType load_tile(Image *p_cp, Image *pages,
                                   XCFDocInfo *inDocInfo,
                                   XCFLayerInfo *inLayerInfo,
                                   size_t data_length, ExceptionInfo *group) {
  ssize_t intf;
  register ssize_t x;
  register Quantum *q;
  ssize_t count;
  unsigned char *opacity;
  XCFPixelInfo *need, *xcfodata;
  need = (XCFPixelInfo *)AcquireQuantumMemory(
      MagickMax(data_length, pages->columns * pages->rows), sizeof(*need));
  if ((XCFPixelInfo *)NULL == need)
    ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                         p_cp->filename);
  xcfodata = need;
  opacity = (unsigned char *)need;
  count = ReadBlob(p_cp, data_length, (unsigned char *)need);
  if ((ssize_t)data_length != count)
    ThrowBinaryException(CorruptImageError, "NotEnoughPixelData",
                         p_cp->filename);
  for (intf = 0; (ssize_t)pages->rows > intf; intf++) {
    q = GetAuthenticPixels(pages, 0, intf, pages->columns, 1, group);
    if ((Quantum *)NULL == q)
      break;
    if (GIMP_GRAY != inDocInfo->image_type)
      if (inDocInfo->image_type == GIMP_RGB) {
        x = 0;
        while (x < (ssize_t)pages->columns) {
          SetPixelRed(pages, ScaleCharToQuantum(need->red), q);
          SetPixelGreen(pages, ScaleCharToQuantum(need->green), q);
          SetPixelBlue(pages, ScaleCharToQuantum(need->blue), q);
          SetPixelAlpha(
              pages,
              need->alpha == 255U
                  ? TransparentAlpha
                  : ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
              q);
          need++;
          q += GetPixelChannels(pages);
          x++;
        }
      } else {
        x = 0;
        while (x < (ssize_t)pages->columns) {
          SetPixelGray(pages, ScaleCharToQuantum(*opacity), q);
          SetPixelAlpha(
              pages, ScaleCharToQuantum((unsigned char)inLayerInfo->alpha), q);
          opacity++;
          q += GetPixelChannels(pages);
          x++;
        }
      }
    if (SyncAuthenticPixels(pages, group) == MagickFalse)
      break;
  }
  xcfodata = (XCFPixelInfo *)RelinquishMagickMemory(xcfodata);
  return MagickTrue;
}