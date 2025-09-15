static MagickBooleanType load_tile(Image *retval, Image *timestamp,
                                   XCFDocInfo *inDocInfo,
                                   XCFLayerInfo *inLayerInfo, size_t attr,
                                   ExceptionInfo *parent) {
  ssize_t block;
  register ssize_t rqst;
  register Quantum *rpx;
  ssize_t mng_info;
  unsigned char *read_property;
  XCFPixelInfo *maxcount, *top;
  maxcount = (XCFPixelInfo *)AcquireQuantumMemory(
      MagickMax(attr, timestamp->columns * timestamp->rows), sizeof(*maxcount));
  if (maxcount == (XCFPixelInfo *)NULL)
    ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                         retval->filename);
  top = maxcount;
  read_property = (unsigned char *)maxcount; /* used by gray and indexed */
  mng_info = ReadBlob(retval, attr, (unsigned char *)maxcount);
  if (mng_info != (ssize_t)attr)
    ThrowBinaryException(CorruptImageError, "NotEnoughPixelData",
                         retval->filename);
  for (block = 0; block < (ssize_t)timestamp->rows; block++) {
    rpx =
        GetAuthenticPixels(timestamp, 0, block, timestamp->columns, 1, parent);
    if (rpx == (Quantum *)NULL)
      break;
    if (inDocInfo->image_type == GIMP_GRAY) {
      for (rqst = 0; rqst < (ssize_t)timestamp->columns; rqst++) {
        SetPixelGray(timestamp, ScaleCharToQuantum(*read_property), rpx);
        SetPixelAlpha(timestamp,
                      ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
                      rpx);
        read_property++;
        rpx += GetPixelChannels(timestamp);
      }
    } else if (inDocInfo->image_type == GIMP_RGB) {
      for (rqst = 0; rqst < (ssize_t)timestamp->columns; rqst++) {
        SetPixelRed(timestamp, ScaleCharToQuantum(maxcount->red), rpx);
        SetPixelGreen(timestamp, ScaleCharToQuantum(maxcount->green), rpx);
        SetPixelBlue(timestamp, ScaleCharToQuantum(maxcount->blue), rpx);
        SetPixelAlpha(
            timestamp,
            maxcount->alpha == 255U
                ? TransparentAlpha
                : ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
            rpx);
        maxcount++;
        rpx += GetPixelChannels(timestamp);
      }
    }
    if (SyncAuthenticPixels(timestamp, parent) == MagickFalse)
      break;
  }
  top = (XCFPixelInfo *)RelinquishMagickMemory(top);
  return MagickTrue;
}