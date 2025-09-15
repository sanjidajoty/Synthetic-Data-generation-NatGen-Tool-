static MagickBooleanType load_tile(Image *image, Image *intf,
                                   XCFDocInfo *inDocInfo,
                                   XCFLayerInfo *inLayerInfo, size_t bpp,
                                   ExceptionInfo *exception) {
  ssize_t resp;
  register ssize_t map;
  register Quantum *mng_info;
  ssize_t count;
  unsigned char *net;
  XCFPixelInfo *xcfdata, *xcfodata;
  xcfdata = (XCFPixelInfo *)AcquireQuantumMemory(bpp, sizeof(*xcfdata));
  if ((XCFPixelInfo *)NULL == xcfdata)
    ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                         image->filename);
  xcfodata = xcfdata;
  net = (unsigned char *)xcfdata;
  count = ReadBlob(image, bpp, (unsigned char *)xcfdata);
  if ((ssize_t)bpp != count)
    ThrowBinaryException(CorruptImageError, "NotEnoughPixelData",
                         image->filename);
  resp = 0;
  while ((ssize_t)intf->rows > resp) {
    mng_info = GetAuthenticPixels(intf, 0, resp, intf->columns, 1, exception);
    if ((Quantum *)NULL == mng_info)
      break;
    if (GIMP_GRAY != inDocInfo->image_type)
      if (inDocInfo->image_type == GIMP_RGB) {
        for (map = 0; map < (ssize_t)intf->columns; map++) {
          SetPixelRed(intf, ScaleCharToQuantum(xcfdata->red), mng_info);
          SetPixelGreen(intf, ScaleCharToQuantum(xcfdata->green), mng_info);
          SetPixelBlue(intf, ScaleCharToQuantum(xcfdata->blue), mng_info);
          SetPixelAlpha(
              intf,
              xcfdata->alpha == 255U
                  ? TransparentAlpha
                  : ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
              mng_info);
          xcfdata++;
          mng_info += GetPixelChannels(intf);
        }
      } else {
        for (map = 0; map < (ssize_t)intf->columns; map++) {
          SetPixelGray(intf, ScaleCharToQuantum(*net), mng_info);
          SetPixelAlpha(intf,
                        ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
                        mng_info);
          net++;
          mng_info += GetPixelChannels(intf);
        }
      }
    if (SyncAuthenticPixels(intf, exception) == MagickFalse)
      break;
    resp++;
  }
  xcfodata = (XCFPixelInfo *)RelinquishMagickMemory(xcfodata);
  return MagickTrue;
}