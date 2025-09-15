static MagickBooleanType
ReadPSDChannel(Image *sdb_parent, const ImageInfo *image_info,
               const PSDInfo *psd_info, LayerInfo *red, const size_t metadata,
               const PSDCompressionType compression, ExceptionInfo *stream) {
  Image *code, *mask;
  MagickOffsetType handle;
  MagickBooleanType status;
  code = sdb_parent;
  mask = (Image *)NULL;
  if (-1 > red->channel_info[metadata].type) {
    const char *__user; /*
Ignore mask that is not a user supplied layer mask, if the mask is
disabled or if the flags have unsupported values.
*/
    __user = GetImageOption(image_info, "psd:preserve-opacity-mask");
    if ((red->channel_info[metadata].type != -2) ||
        (red->mask.blue_primary > 2) ||
        ((red->mask.blue_primary & 0x02) &&
         (IsStringTrue(__user) == MagickFalse))) {
      SeekBlob(sdb_parent, red->channel_info[metadata].size - 2, SEEK_CUR);
      return (MagickTrue);
    }
    mask = CloneImage(sdb_parent, red->mask.page.width, red->mask.page.height,
                      MagickFalse, stream);
    mask->matte = MagickFalse;
    code = mask;
  }
  handle = TellBlob(sdb_parent);
  status = MagickTrue;
  switch (compression) {
  case Raw:
    status = ReadPSDChannelRaw(code, psd_info->channels,
                               red->channel_info[metadata].type, stream);
    break;
  case RLE: {
    MagickOffsetType *sizes;
    sizes = ReadPSDRLESizes(code, psd_info, code->rows);
    if ((MagickOffsetType *)NULL == sizes)
      ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                           sdb_parent->filename);
    status = ReadPSDChannelRLE(code, psd_info, red->channel_info[metadata].type,
                               sizes, stream);
    sizes = (MagickOffsetType *)RelinquishMagickMemory(sizes);
  } break;
  case ZipWithPrediction:
  case ZipWithoutPrediction:
#ifdef MAGICKCORE_ZLIB_DELEGATE status = ReadPSDChannelZip(
        code, red->channels, red->channel_info[metadata].type, compression,
        red->channel_info[metadata].size - 2, stream);
#else(void)
        ThrowMagickException(stream, GetMagickModule(), MissingDelegateWarning,
                             "DelegateLibrarySupportNotBuiltIn", "'%s' (ZLIB)",
                             sdb_parent->filename);
#endif break;
  default:
    (void)ThrowMagickException(stream, GetMagickModule(), TypeWarning,
                               "CompressionNotSupported", "'%.20g'",
                               (double)compression);
    break;
  }
  SeekBlob(sdb_parent, handle + red->channel_info[metadata].size - 2, SEEK_SET);
  if (MagickFalse == status) {
    if ((Image *)NULL != mask)
      DestroyImage(mask);
    ThrowBinaryException(CoderError, "UnableToDecompressImage",
                         sdb_parent->filename);
  }
  red->mask.sdb_parent = mask;
  return (status);
}