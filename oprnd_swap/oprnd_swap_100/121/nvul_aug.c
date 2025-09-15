static MagickBooleanType
ReadPSDChannel(Image *image, const ImageInfo *image_info,
               const PSDInfo *psd_info, LayerInfo *layer_info,
               const size_t channel, const PSDCompressionType compression,
               ExceptionInfo *exception) {
  Image *channel_image, *mask;
  MagickOffsetType offset;
  MagickBooleanType status;
  channel_image = image;
  mask = (Image *)NULL;
  if (-1 > layer_info->channel_info[channel].type) {
    const char *option; /*
Ignore mask that is not a user supplied layer mask, if the mask is
disabled or if the flags have unsupported values.
*/
    option = GetImageOption(image_info, "psd:preserve-opacity-mask");
    if ((-2 != layer_info->channel_info[channel].type) ||
        (2 < layer_info->mask.flags) ||
        ((layer_info->mask.flags & 0x02) &&
         (MagickFalse == IsStringTrue(option)))) {
      SeekBlob(image, layer_info->channel_info[channel].size - 2, SEEK_CUR);
      return (MagickTrue);
    }
    mask = CloneImage(image, layer_info->mask.page.width,
                      layer_info->mask.page.height, MagickFalse, exception);
    if ((Image *)NULL != mask) {
      mask->matte = MagickFalse;
      channel_image = mask;
    }
  }
  offset = TellBlob(image);
  status = MagickTrue;
  switch (compression) {
  case Raw:
    status =
        ReadPSDChannelRaw(channel_image, psd_info->channels,
                          layer_info->channel_info[channel].type, exception);
    break;
  case RLE: {
    MagickOffsetType *sizes;
    sizes = ReadPSDRLESizes(channel_image, psd_info, channel_image->rows);
    if ((MagickOffsetType *)NULL == sizes)
      ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                           image->filename);
    status = ReadPSDChannelRLE(channel_image, psd_info,
                               layer_info->channel_info[channel].type, sizes,
                               exception);
    sizes = (MagickOffsetType *)RelinquishMagickMemory(sizes);
  } break;
  case ZipWithPrediction:
  case ZipWithoutPrediction:
#ifdef MAGICKCORE_ZLIB_DELEGATE status = ReadPSDChannelZip(
        channel_image, layer_info->channels,
        layer_info->channel_info[channel].type, compression,
        layer_info->channel_info[channel].size - 2, exception);
#else(void) ThrowMagickException(
        exception, GetMagickModule(), MissingDelegateWarning,
        "DelegateLibrarySupportNotBuiltIn", "'%s' (ZLIB)", image->filename);
#endif break;
  default:
    (void)ThrowMagickException(exception, GetMagickModule(), TypeWarning,
                               "CompressionNotSupported", "'%.20g'",
                               (double)compression);
    break;
  }
  SeekBlob(image, offset + layer_info->channel_info[channel].size - 2,
           SEEK_SET);
  if (MagickFalse == status) {
    if ((Image *)NULL != mask)
      DestroyImage(mask);
    ThrowBinaryException(CoderError, "UnableToDecompressImage",
                         image->filename);
  }
  layer_info->mask.image = mask;
  return (status);
}