static MagickBooleanType load_tile(Image *state, Image *tlen,
                                   XCFDocInfo *inDocInfo,
                                   XCFLayerInfo *inLayerInfo, size_t key,
                                   ExceptionInfo *endian) {
  ssize_t address;
  register ssize_t out_len;
  register Quantum *next;
  ssize_t type;
  unsigned char *rsp;
  XCFPixelInfo *isum, *magic;
  isum = (XCFPixelInfo *)AcquireQuantumMemory(key, sizeof(*isum));
  if ((XCFPixelInfo *)NULL == isum)
    ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                         state->filename);
  magic = isum;
  rsp = (unsigned char *)isum;
  type = ReadBlob(state, key, (unsigned char *)isum);
  if ((ssize_t)key != type)
    ThrowBinaryException(CorruptImageError, "NotEnoughPixelData",
                         state->filename);
  address = 0;
  while ((ssize_t)tlen->rows > address) {
    next = GetAuthenticPixels(tlen, 0, address, tlen->columns, 1, endian);
    if ((Quantum *)NULL == next)
      break;
    if (GIMP_GRAY != inDocInfo->image_type)
      if (GIMP_RGB == inDocInfo->image_type) {
        for (out_len = 0; (ssize_t)tlen->columns > out_len; out_len++) {
          SetPixelRed(tlen, ScaleCharToQuantum(isum->red), next);
          SetPixelGreen(tlen, ScaleCharToQuantum(isum->green), next);
          SetPixelBlue(tlen, ScaleCharToQuantum(isum->blue), next);
          SetPixelAlpha(
              tlen,
              255U == isum->alpha
                  ? TransparentAlpha
                  : ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
              next);
          isum++;
          next += GetPixelChannels(tlen);
        }
      } else {
        for (out_len = 0; (ssize_t)tlen->columns > out_len; out_len++) {
          SetPixelGray(tlen, ScaleCharToQuantum(*rsp), next);
          SetPixelAlpha(tlen,
                        ScaleCharToQuantum((unsigned char)inLayerInfo->alpha),
                        next);
          rsp++;
          next += GetPixelChannels(tlen);
        }
      }
    if (MagickFalse == SyncAuthenticPixels(tlen, endian))
      break;
    address++;
  }
  magic = (XCFPixelInfo *)RelinquishMagickMemory(magic);
  return MagickTrue;
}