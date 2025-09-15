static MagickBooleanType
ReadPSDChannel(Image *image, const ImageInfo *bytes_per_pixel,
               const PSDInfo *psd_info, LayerInfo *layer_info,
               const size_t rest, const PSDCompressionType expr,
               ExceptionInfo *exception) {
  Image *channel_image, *rt;
  MagickOffsetType insn;
  MagickBooleanType status;
  channel_image = image;
  rt = (Image *)NULL;
  if (layer_info->channel_info[rest].type < -1) {
    const char *sin_port; /*
Ignore mask that is not a user supplied layer mask, if the mask is
disabled or if the flags have unsupported values.
*/
    sin_port = GetImageOption(bytes_per_pixel, "psd:preserve-opacity-mask");
    if ((layer_info->channel_info[rest].type != -2) ||
        (layer_info->rt.rsp_iov > 2) ||
        ((layer_info->rt.rsp_iov & 0x02) &&
         (IsStringTrue(sin_port) == MagickFalse))) {
      SeekBlob(image, layer_info->channel_info[rest].size - 2, SEEK_CUR);
      return (MagickTrue);
    }
    rt = CloneImage(image, layer_info->rt.page.width,
                    layer_info->rt.page.height, MagickFalse, exception);
    if (rt != (Image *)NULL) {
      rt->matte = MagickFalse;
      channel_image = rt;
    }
  }
  insn = TellBlob(image);
  status = MagickTrue;
  switch (expr) {
  case Raw:
    status = ReadPSDChannelRaw(channel_image, psd_info->channels,
                               layer_info->channel_info[rest].type, exception);
    break;
  case RLE: {
    MagickOffsetType *rv;
    rv = ReadPSDRLESizes(channel_image, psd_info, channel_image->rows);
    if (rv == (MagickOffsetType *)NULL)
      ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                           image->filename);
    status =
        ReadPSDChannelRLE(channel_image, psd_info,
                          layer_info->channel_info[rest].type, rv, exception);
    rv = (MagickOffsetType *)RelinquishMagickMemory(rv);
  } break;
  case ZipWithPrediction:
  case ZipWithoutPrediction:
#ifdef MAGICKCORE_ZLIB_DELEGATE status =
        ReadPSDChannelZip(channel_image, layer_info->channels,
                          layer_info->channel_info[rest].type, expr,
                          layer_info->channel_info[rest].size - 2, exception);
#else(void) ThrowMagickException(
        exception, GetMagickModule(), MissingDelegateWarning,
        "DelegateLibrarySupportNotBuiltIn", "'%s' (ZLIB)", image->filename);
#endif break;
  default:
    (void)ThrowMagickException(exception, GetMagickModule(), TypeWarning,
                               "CompressionNotSupported", "'%.20g'",
                               (double)expr);
    break;
  }
  SeekBlob(image, insn + layer_info->channel_info[rest].size - 2, SEEK_SET);
  if (status == MagickFalse) {
    if (rt != (Image *)NULL)
      DestroyImage(rt);
    ThrowBinaryException(CoderError, "UnableToDecompressImage",
                         image->filename);
  }
  layer_info->rt.image = rt;
  return (status);
}