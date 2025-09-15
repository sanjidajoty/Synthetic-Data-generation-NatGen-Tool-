static MagickBooleanType load_tile(Image *scene, Image *class_name,
                                   XCFDocInfo *inDocInfo,
                                   XCFLayerInfo *inLayerInfo, size_t n,
                                   ExceptionInfo *oldval) {
  ssize_t minlen;
  register ssize_t group;
  register Quantum *debug;
  ssize_t avail_out;
  unsigned char *first;
  XCFPixelInfo *line, *ii;
  line = (XCFPixelInfo *)AcquireQuantumMemory(
      MagickMax(n, class_name->columns * class_name->rows), sizeof(*line));
  if ((XCFPixelInfo *)NULL == line)
    ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                         scene->filename);
  ii = line;
  first = (unsigned char *)line;
  avail_out = ReadBlob(scene, n, (unsigned char *)line);
  if ((ssize_t)n != avail_out)
    ThrowBinaryException(CorruptImageError, "NotEnoughPixelData",
                         scene->filename);
  for (minlen = 0; (ssize_t)class_name->rows > minlen; minlen++) {
    debug = GetAuthenticPixels(class_name, 0, minlen, class_name->columns, 1,
                               oldval);
    if ((Quantum *)NULL == debug)
      break;
    if (GIMP_GRAY != inDocInfo->image_type)
      if (GIMP_RGB == inDocInfo->image_type) {
        group = 0;
        while ((ssize_t)class_name->columns > group) {
          SetPixelRed(class_name, ScaleCharToQuantum(line->red), debug);
          SetPixelGreen(class_name, ScaleCharToQuantum(line->green), debug);
          SetPixelBlue(class_name, ScaleCharToQuantum(line->blue), debug);
          SetPixelAlpha(
              class_name,
              255U == line->alpha
                  ? TransparentAlpha
                  : ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
              debug);
          line++;
          debug += GetPixelChannels(class_name);
          group++;
        }
      } else {
        group = 0;
        while ((ssize_t)class_name->columns > group) {
          SetPixelGray(class_name, ScaleCharToQuantum(*first), debug);
          SetPixelAlpha(class_name,
                        ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
                        debug);
          first++;
          debug += GetPixelChannels(class_name);
          group++;
        }
      }
    if (MagickFalse == SyncAuthenticPixels(class_name, oldval))
      break;
  }
  ii = (XCFPixelInfo *)RelinquishMagickMemory(ii);
  return MagickTrue;
}