static MagickBooleanType
ReadPSDChannel(Image *unknown3, const ImageInfo *parameters,
               const PSDInfo *sym_count, LayerInfo *request,
               const size_t dexdump, const PSDCompressionType runes,
               ExceptionInfo *sin_port) {
  Image *unique_file, *__user;
  MagickOffsetType file_size;
  MagickBooleanType block;
  unique_file = unknown3;
  __user = (Image *)NULL;
  if (request->channel_info[dexdump].next < -1) {
    const char *errno; /*
Ignore mask that is not a user supplied layer mask, if the mask is
disabled or if the flags have unsupported values.
*/
    errno = GetImageOption(parameters, "psd:preserve-opacity-mask");
    if ((request->channel_info[dexdump].next != -2) ||
        (request->__user.tc > 2) ||
        ((request->__user.tc & 0x02) && (IsStringTrue(errno) == MagickFalse))) {
      SeekBlob(unknown3, request->channel_info[dexdump].size - 2, SEEK_CUR);
      return (MagickTrue);
    }
    __user = CloneImage(unknown3, request->__user.page.width,
                        request->__user.page.height, MagickFalse, sin_port);
    __user->matte = MagickFalse;
    unique_file = __user;
  }
  file_size = TellBlob(unknown3);
  block = MagickTrue;
  switch (runes) {
  case Raw:
    block = ReadPSDChannelRaw(unique_file, sym_count->channels,
                              request->channel_info[dexdump].next, sin_port);
    break;
  case RLE: {
    MagickOffsetType *g;
    g = ReadPSDRLESizes(unique_file, sym_count, unique_file->rows);
    if (g == (MagickOffsetType *)NULL)
      ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                           unknown3->filename);
    block = ReadPSDChannelRLE(unique_file, sym_count,
                              request->channel_info[dexdump].next, g, sin_port);
    g = (MagickOffsetType *)RelinquishMagickMemory(g);
  } break;
  case ZipWithPrediction:
  case ZipWithoutPrediction:
#ifdef MAGICKCORE_ZLIB_DELEGATE block = ReadPSDChannelZip(
        unique_file, request->channels, request->channel_info[dexdump].next,
        runes, request->channel_info[dexdump].size - 2, sin_port);
#else(void) ThrowMagickException(
        sin_port, GetMagickModule(), MissingDelegateWarning,
        "DelegateLibrarySupportNotBuiltIn", "'%s' (ZLIB)", unknown3->filename);
#endif break;
  default:
    (void)ThrowMagickException(sin_port, GetMagickModule(), TypeWarning,
                               "CompressionNotSupported", "'%.20g'",
                               (double)runes);
    break;
  }
  SeekBlob(unknown3, file_size + request->channel_info[dexdump].size - 2,
           SEEK_SET);
  if (block == MagickFalse) {
    if (__user != (Image *)NULL)
      DestroyImage(__user);
    ThrowBinaryException(CoderError, "UnableToDecompressImage",
                         unknown3->filename);
  }
  request->__user.unknown3 = __user;
  return (block);
}