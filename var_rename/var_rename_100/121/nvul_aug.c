static MagickBooleanType ReadPSDChannel(Image *maxcount, const ImageInfo *scene,
                                        const PSDInfo *a, LayerInfo *pb,
                                        const size_t marker,
                                        const PSDCompressionType max,
                                        ExceptionInfo *run) {
  Image *samples_per_pixel, *op;
  MagickOffsetType file;
  MagickBooleanType cp;
  samples_per_pixel = maxcount;
  op = (Image *)NULL;
  if (pb->channel_info[marker].num < -1) {
    const char *dummy; /*
Ignore mask that is not a user supplied layer mask, if the mask is
disabled or if the flags have unsupported values.
*/
    dummy = GetImageOption(scene, "psd:preserve-opacity-mask");
    if ((pb->channel_info[marker].num != -2) || (pb->op.types_size > 2) ||
        ((pb->op.types_size & 0x02) && (IsStringTrue(dummy) == MagickFalse))) {
      SeekBlob(maxcount, pb->channel_info[marker].size - 2, SEEK_CUR);
      return (MagickTrue);
    }
    op = CloneImage(maxcount, pb->op.page.width, pb->op.page.height,
                    MagickFalse, run);
    if (op != (Image *)NULL) {
      op->matte = MagickFalse;
      samples_per_pixel = op;
    }
  }
  file = TellBlob(maxcount);
  cp = MagickTrue;
  switch (max) {
  case Raw:
    cp = ReadPSDChannelRaw(samples_per_pixel, a->channels,
                           pb->channel_info[marker].num, run);
    break;
  case RLE: {
    MagickOffsetType *planes;
    planes = ReadPSDRLESizes(samples_per_pixel, a, samples_per_pixel->rows);
    if (planes == (MagickOffsetType *)NULL)
      ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                           maxcount->filename);
    cp = ReadPSDChannelRLE(samples_per_pixel, a, pb->channel_info[marker].num,
                           planes, run);
    planes = (MagickOffsetType *)RelinquishMagickMemory(planes);
  } break;
  case ZipWithPrediction:
  case ZipWithoutPrediction:
#ifdef MAGICKCORE_ZLIB_DELEGATE cp = ReadPSDChannelZip(
        samples_per_pixel, pb->channels, pb->channel_info[marker].num, max,
        pb->channel_info[marker].size - 2, run);
#else(void) ThrowMagickException(
        run, GetMagickModule(), MissingDelegateWarning,
        "DelegateLibrarySupportNotBuiltIn", "'%s' (ZLIB)", maxcount->filename);
#endif break;
  default:
    (void)ThrowMagickException(run, GetMagickModule(), TypeWarning,
                               "CompressionNotSupported", "'%.20g'",
                               (double)max);
    break;
  }
  SeekBlob(maxcount, file + pb->channel_info[marker].size - 2, SEEK_SET);
  if (cp == MagickFalse) {
    if (op != (Image *)NULL)
      DestroyImage(op);
    ThrowBinaryException(CoderError, "UnableToDecompressImage",
                         maxcount->filename);
  }
  pb->op.maxcount = op;
  return (cp);
}