static MagickBooleanType load_tile(Image *image, Image *tile_image,
                                   XCFDocInfo *inDocInfo,
                                   XCFLayerInfo *inLayerInfo,
                                   size_t data_length,
                                   ExceptionInfo *exception) {
  ssize_t y;
  register ssize_t x;
  register Quantum *q;
  ssize_t count;
  unsigned char *graydata;
  XCFPixelInfo *xcfdata, *xcfodata;
  xcfdata = (XCFPixelInfo *)AcquireQuantumMemory(
      MagickMax(data_length, tile_image->columns * tile_image->rows),
      sizeof(*xcfdata));
  if ((XCFPixelInfo *)NULL == xcfdata)
    ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                         image->filename);
  xcfodata = xcfdata;
  graydata = (unsigned char *)xcfdata; /* used by gray and indexed */
  count = ReadBlob(image, data_length, (unsigned char *)xcfdata);
  if ((ssize_t)data_length != count)
    ThrowBinaryException(CorruptImageError, "NotEnoughPixelData",
                         image->filename);
  for (y = 0; (ssize_t)tile_image->rows > y; y++) {
    q = GetAuthenticPixels(tile_image, 0, y, tile_image->columns, 1, exception);
    if ((Quantum *)NULL == q)
      break;
    if (GIMP_GRAY == inDocInfo->image_type) {
      for (x = 0; (ssize_t)tile_image->columns > x; x++) {
        SetPixelGray(tile_image, ScaleCharToQuantum(*graydata), q);
        SetPixelAlpha(tile_image,
                      ScaleCharToQuantum((unsigned char)inLayerInfo->alpha), q);
        graydata++;
        q += GetPixelChannels(tile_image);
      }
    } else if (GIMP_RGB == inDocInfo->image_type) {
      for (x = 0; (ssize_t)tile_image->columns > x; x++) {
        SetPixelRed(tile_image, ScaleCharToQuantum(xcfdata->red), q);
        SetPixelGreen(tile_image, ScaleCharToQuantum(xcfdata->green), q);
        SetPixelBlue(tile_image, ScaleCharToQuantum(xcfdata->blue), q);
        SetPixelAlpha(
            tile_image,
            255U == xcfdata->alpha
                ? TransparentAlpha
                : ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
            q);
        xcfdata++;
        q += GetPixelChannels(tile_image);
      }
    }
    if (MagickFalse == SyncAuthenticPixels(tile_image, exception))
      break;
  }
  xcfodata = (XCFPixelInfo *)RelinquishMagickMemory(xcfodata);
  return MagickTrue;
}