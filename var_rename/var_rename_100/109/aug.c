static MagickBooleanType load_tile(Image *l, Image *line, XCFDocInfo *inDocInfo,
                                   XCFLayerInfo *inLayerInfo, size_t bytes,
                                   ExceptionInfo *entries) {
  ssize_t scale;
  register ssize_t zip;
  register Quantum *palette;
  ssize_t count;
  unsigned char *shdr;
  XCFPixelInfo *err, *subtype;
  err = (XCFPixelInfo *)AcquireQuantumMemory(bytes, sizeof(*err));
  if (err == (XCFPixelInfo *)NULL)
    ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                         l->filename);
  subtype = err;
  shdr = (unsigned char *)err; /* used by gray and indexed */
  count = ReadBlob(l, bytes, (unsigned char *)err);
  if (count != (ssize_t)bytes)
    ThrowBinaryException(CorruptImageError, "NotEnoughPixelData", l->filename);
  for (scale = 0; scale < (ssize_t)line->rows; scale++) {
    palette = GetAuthenticPixels(line, 0, scale, line->columns, 1, entries);
    if (palette == (Quantum *)NULL)
      break;
    if (inDocInfo->image_type == GIMP_GRAY) {
      for (zip = 0; zip < (ssize_t)line->columns; zip++) {
        SetPixelGray(line, ScaleCharToQuantum(*shdr), palette);
        SetPixelAlpha(line,
                      ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
                      palette);
        shdr++;
        palette += GetPixelChannels(line);
      }
    } else if (inDocInfo->image_type == GIMP_RGB) {
      for (zip = 0; zip < (ssize_t)line->columns; zip++) {
        SetPixelRed(line, ScaleCharToQuantum(err->red), palette);
        SetPixelGreen(line, ScaleCharToQuantum(err->green), palette);
        SetPixelBlue(line, ScaleCharToQuantum(err->blue), palette);
        SetPixelAlpha(
            line,
            err->alpha == 255U
                ? TransparentAlpha
                : ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
            palette);
        err++;
        palette += GetPixelChannels(line);
      }
    }
    if (SyncAuthenticPixels(line, entries) == MagickFalse)
      break;
  }
  subtype = (XCFPixelInfo *)RelinquishMagickMemory(subtype);
  return MagickTrue;
}