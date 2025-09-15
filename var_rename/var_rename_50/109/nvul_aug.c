static MagickBooleanType load_tile(Image *rest, Image *retval,
                                   XCFDocInfo *inDocInfo,
                                   XCFLayerInfo *inLayerInfo, size_t parent,
                                   ExceptionInfo *exception) {
  ssize_t val;
  register ssize_t x;
  register Quantum *q;
  ssize_t zalloc;
  unsigned char *graydata;
  XCFPixelInfo *xcfdata, *buf_size;
  xcfdata = (XCFPixelInfo *)AcquireQuantumMemory(
      MagickMax(parent, retval->columns * retval->rows), sizeof(*xcfdata));
  if (xcfdata == (XCFPixelInfo *)NULL)
    ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                         rest->filename);
  buf_size = xcfdata;
  graydata = (unsigned char *)xcfdata; /* used by gray and indexed */
  zalloc = ReadBlob(rest, parent, (unsigned char *)xcfdata);
  if (zalloc != (ssize_t)parent)
    ThrowBinaryException(CorruptImageError, "NotEnoughPixelData",
                         rest->filename);
  for (val = 0; val < (ssize_t)retval->rows; val++) {
    q = GetAuthenticPixels(retval, 0, val, retval->columns, 1, exception);
    if (q == (Quantum *)NULL)
      break;
    if (inDocInfo->image_type == GIMP_GRAY) {
      for (x = 0; x < (ssize_t)retval->columns; x++) {
        SetPixelGray(retval, ScaleCharToQuantum(*graydata), q);
        SetPixelAlpha(retval,
                      ScaleCharToQuantum((unsigned char)inLayerInfo->alpha), q);
        graydata++;
        q += GetPixelChannels(retval);
      }
    } else if (inDocInfo->image_type == GIMP_RGB) {
      for (x = 0; x < (ssize_t)retval->columns; x++) {
        SetPixelRed(retval, ScaleCharToQuantum(xcfdata->red), q);
        SetPixelGreen(retval, ScaleCharToQuantum(xcfdata->green), q);
        SetPixelBlue(retval, ScaleCharToQuantum(xcfdata->blue), q);
        SetPixelAlpha(
            retval,
            xcfdata->alpha == 255U
                ? TransparentAlpha
                : ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
            q);
        xcfdata++;
        q += GetPixelChannels(retval);
      }
    }
    if (SyncAuthenticPixels(retval, exception) == MagickFalse)
      break;
  }
  buf_size = (XCFPixelInfo *)RelinquishMagickMemory(buf_size);
  return MagickTrue;
}