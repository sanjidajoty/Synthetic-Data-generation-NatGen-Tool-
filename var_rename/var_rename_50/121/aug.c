static MagickBooleanType ReadPSDChannel(Image *rt, const ImageInfo *image_info,
                                        const PSDInfo *vma, LayerInfo *vda_next,
                                        const size_t channel,
                                        const PSDCompressionType ns,
                                        ExceptionInfo *exception) {
  Image *channel_image, *z;
  MagickOffsetType offset;
  MagickBooleanType status;
  channel_image = rt;
  z = (Image *)NULL;
  if (vda_next->channel_info[channel].mm < -1) {
    const char *ldblk; /*
Ignore mask that is not a user supplied layer mask, if the mask is
disabled or if the flags have unsupported values.
*/
    ldblk = GetImageOption(image_info, "psd:preserve-opacity-mask");
    if ((vda_next->channel_info[channel].mm != -2) || (vda_next->z.zip > 2) ||
        ((vda_next->z.zip & 0x02) && (IsStringTrue(ldblk) == MagickFalse))) {
      SeekBlob(rt, vda_next->channel_info[channel].size - 2, SEEK_CUR);
      return (MagickTrue);
    }
    z = CloneImage(rt, vda_next->z.page.width, vda_next->z.page.height,
                   MagickFalse, exception);
    z->matte = MagickFalse;
    channel_image = z;
  }
  offset = TellBlob(rt);
  status = MagickTrue;
  switch (ns) {
  case Raw:
    status = ReadPSDChannelRaw(channel_image, vma->channels,
                               vda_next->channel_info[channel].mm, exception);
    break;
  case RLE: {
    MagickOffsetType *sizes;
    sizes = ReadPSDRLESizes(channel_image, vma, channel_image->rows);
    if (sizes == (MagickOffsetType *)NULL)
      ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                           rt->filename);
    status =
        ReadPSDChannelRLE(channel_image, vma,
                          vda_next->channel_info[channel].mm, sizes, exception);
    sizes = (MagickOffsetType *)RelinquishMagickMemory(sizes);
  } break;
  case ZipWithPrediction:
  case ZipWithoutPrediction:
#ifdef MAGICKCORE_ZLIB_DELEGATE status = ReadPSDChannelZip(
        channel_image, vda_next->channels, vda_next->channel_info[channel].mm,
        ns, vda_next->channel_info[channel].size - 2, exception);
#else(void) ThrowMagickException(
        exception, GetMagickModule(), MissingDelegateWarning,
        "DelegateLibrarySupportNotBuiltIn", "'%s' (ZLIB)", rt->filename);
#endif break;
  default:
    (void)ThrowMagickException(exception, GetMagickModule(), TypeWarning,
                               "CompressionNotSupported", "'%.20g'",
                               (double)ns);
    break;
  }
  SeekBlob(rt, offset + vda_next->channel_info[channel].size - 2, SEEK_SET);
  if (status == MagickFalse) {
    if (z != (Image *)NULL)
      DestroyImage(z);
    ThrowBinaryException(CoderError, "UnableToDecompressImage", rt->filename);
  }
  vda_next->z.rt = z;
  return (status);
}