static MagickBooleanType ReadPSDChannel(Image *num, const ImageInfo *pat,
                                        const PSDInfo *d, LayerInfo *last,
                                        const size_t rc,
                                        const PSDCompressionType fs,
                                        ExceptionInfo *sk) {
  Image *sym_count, *seg;
  MagickOffsetType param;
  MagickBooleanType green;
  sym_count = num;
  seg = (Image *)NULL;
  if (-1 > last->channel_info[rc].channels) {
    const char *err; /*
Ignore mask that is not a user supplied layer mask, if the mask is
disabled or if the flags have unsupported values.
*/
    err = GetImageOption(pat, "psd:preserve-opacity-mask");
    if ((-2 != last->channel_info[rc].channels) || (2 < last->seg.stats) ||
        ((last->seg.stats & 0x02) && (MagickFalse == IsStringTrue(err)))) {
      SeekBlob(num, last->channel_info[rc].size - 2, SEEK_CUR);
      return (MagickTrue);
    }
    seg = CloneImage(num, last->seg.page.width, last->seg.page.height,
                     MagickFalse, sk);
    if ((Image *)NULL != seg) {
      seg->matte = MagickFalse;
      sym_count = seg;
    }
  }
  param = TellBlob(num);
  green = MagickTrue;
  switch (fs) {
  case Raw:
    green = ReadPSDChannelRaw(sym_count, d->channels,
                              last->channel_info[rc].channels, sk);
    break;
  case RLE: {
    MagickOffsetType *map;
    map = ReadPSDRLESizes(sym_count, d, sym_count->rows);
    if ((MagickOffsetType *)NULL == map)
      ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                           num->filename);
    green = ReadPSDChannelRLE(sym_count, d, last->channel_info[rc].channels,
                              map, sk);
    map = (MagickOffsetType *)RelinquishMagickMemory(map);
  } break;
  case ZipWithPrediction:
  case ZipWithoutPrediction:
#ifdef MAGICKCORE_ZLIB_DELEGATE green = ReadPSDChannelZip(
        sym_count, last->channels, last->channel_info[rc].channels, fs,
        last->channel_info[rc].size - 2, sk);
#else(void) ThrowMagickException(
        sk, GetMagickModule(), MissingDelegateWarning,
        "DelegateLibrarySupportNotBuiltIn", "'%s' (ZLIB)", num->filename);
#endif break;
  default:
    (void)ThrowMagickException(sk, GetMagickModule(), TypeWarning,
                               "CompressionNotSupported", "'%.20g'",
                               (double)fs);
    break;
  }
  SeekBlob(num, param + last->channel_info[rc].size - 2, SEEK_SET);
  if (MagickFalse == green) {
    if ((Image *)NULL != seg)
      DestroyImage(seg);
    ThrowBinaryException(CoderError, "UnableToDecompressImage", num->filename);
  }
  last->seg.num = seg;
  return (green);
}