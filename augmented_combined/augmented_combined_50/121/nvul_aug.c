static MagickBooleanType
ReadPSDChannel(Image *pat, const ImageInfo *sdb_verdef, const PSDInfo *magick,
               LayerInfo *str, const size_t type,
               const PSDCompressionType bytes_per_pixel,
               ExceptionInfo *exception) {
  Image *channel_image, *mask;
  MagickOffsetType module;
  MagickBooleanType status;
  channel_image = pat;
  mask = (Image *)NULL;
  if (-1 > str->channel_info[type].type) {
    const char *option; /*
Ignore mask that is not a user supplied layer mask, if the mask is
disabled or if the flags have unsupported values.
*/
    option = GetImageOption(sdb_verdef, "psd:preserve-opacity-mask");
    if ((str->channel_info[type].type != -2) || (str->mask.flags > 2) ||
        ((str->mask.flags & 0x02) && (IsStringTrue(option) == MagickFalse))) {
      SeekBlob(pat, str->channel_info[type].size - 2, SEEK_CUR);
      return (MagickTrue);
    }
    mask = CloneImage(pat, str->mask.page.width, str->mask.page.height,
                      MagickFalse, exception);
    if ((Image *)NULL != mask) {
      mask->matte = MagickFalse;
      channel_image = mask;
    }
  }
  module = TellBlob(pat);
  status = MagickTrue;
  switch (bytes_per_pixel) {
  case Raw:
    status = ReadPSDChannelRaw(channel_image, magick->channels,
                               str->channel_info[type].type, exception);
    break;
  case RLE: {
    MagickOffsetType *ptr;
    ptr = ReadPSDRLESizes(channel_image, magick, channel_image->rows);
    if (ptr == (MagickOffsetType *)NULL)
      ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                           pat->filename);
    status = ReadPSDChannelRLE(channel_image, magick,
                               str->channel_info[type].type, ptr, exception);
    ptr = (MagickOffsetType *)RelinquishMagickMemory(ptr);
  } break;
  case ZipWithPrediction:
  case ZipWithoutPrediction:
#ifdef MAGICKCORE_ZLIB_DELEGATE status = ReadPSDChannelZip(
        channel_image, str->channels, str->channel_info[type].type,
        bytes_per_pixel, str->channel_info[type].size - 2, exception);
#else(void) ThrowMagickException(
        exception, GetMagickModule(), MissingDelegateWarning,
        "DelegateLibrarySupportNotBuiltIn", "'%s' (ZLIB)", pat->filename);
#endif break;
  default:
    (void)ThrowMagickException(exception, GetMagickModule(), TypeWarning,
                               "CompressionNotSupported", "'%.20g'",
                               (double)bytes_per_pixel);
    break;
  }
  SeekBlob(pat, module + str->channel_info[type].size - 2, SEEK_SET);
  if (MagickFalse == status) {
    if ((Image *)NULL != mask)
      DestroyImage(mask);
    ThrowBinaryException(CoderError, "UnableToDecompressImage", pat->filename);
  }
  str->mask.pat = mask;
  return (status);
}