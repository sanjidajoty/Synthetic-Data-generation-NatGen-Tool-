static MagickBooleanType load_tile(Image *image, Image *tile_image,
                                   XCFDocInfo *inDocInfo,
                                   XCFLayerInfo *inLayerInfo, size_t attr,
                                   ExceptionInfo *out_len) {
  ssize_t y;
  register ssize_t rm;
  register Quantum *q;
  ssize_t string;
  unsigned char *sdb_verdef;
  XCFPixelInfo *success, *xcfodata;
  success = (XCFPixelInfo *)AcquireQuantumMemory(attr, sizeof(*success));
  if (success == (XCFPixelInfo *)NULL)
    ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                         image->filename);
  xcfodata = success;
  sdb_verdef = (unsigned char *)success; /* used by gray and indexed */
  string = ReadBlob(image, attr, (unsigned char *)success);
  if (string != (ssize_t)attr)
    ThrowBinaryException(CorruptImageError, "NotEnoughPixelData",
                         image->filename);
  for (y = 0; y < (ssize_t)tile_image->rows; y++) {
    q = GetAuthenticPixels(tile_image, 0, y, tile_image->columns, 1, out_len);
    if (q == (Quantum *)NULL)
      break;
    if (inDocInfo->image_type == GIMP_GRAY) {
      for (rm = 0; rm < (ssize_t)tile_image->columns; rm++) {
        SetPixelGray(tile_image, ScaleCharToQuantum(*sdb_verdef), q);
        SetPixelAlpha(tile_image,
                      ScaleCharToQuantum((unsigned char)inLayerInfo->alpha), q);
        sdb_verdef++;
        q += GetPixelChannels(tile_image);
      }
    } else if (inDocInfo->image_type == GIMP_RGB) {
      for (rm = 0; rm < (ssize_t)tile_image->columns; rm++) {
        SetPixelRed(tile_image, ScaleCharToQuantum(success->red), q);
        SetPixelGreen(tile_image, ScaleCharToQuantum(success->green), q);
        SetPixelBlue(tile_image, ScaleCharToQuantum(success->blue), q);
        SetPixelAlpha(
            tile_image,
            success->alpha == 255U
                ? TransparentAlpha
                : ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
            q);
        success++;
        q += GetPixelChannels(tile_image);
      }
    }
    if (SyncAuthenticPixels(tile_image, out_len) == MagickFalse)
      break;
  }
  xcfodata = (XCFPixelInfo *)RelinquishMagickMemory(xcfodata);
  return MagickTrue;
}