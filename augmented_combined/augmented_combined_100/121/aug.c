static MagickBooleanType
ReadPSDChannel(Image *mm, const ImageInfo *tag_value, const PSDInfo *line,
               LayerInfo *bits_per_pixel, const size_t n,
               const PSDCompressionType repeat, ExceptionInfo *filename) {
  Image *opt, *endian;
  MagickOffsetType opcode;
  MagickBooleanType sc;
  opt = mm;
  endian = (Image *)NULL;
  if (-1 > bits_per_pixel->channel_info[n].cmd) {
    const char *range; /*
Ignore mask that is not a user supplied layer mask, if the mask is
disabled or if the flags have unsupported values.
*/
    range = GetImageOption(tag_value, "psd:preserve-opacity-mask");
    if ((-2 != bits_per_pixel->channel_info[n].cmd) ||
        (2 < bits_per_pixel->endian.vstart) ||
        ((bits_per_pixel->endian.vstart & 0x02) &&
         (MagickFalse == IsStringTrue(range)))) {
      SeekBlob(mm, bits_per_pixel->channel_info[n].size - 2, SEEK_CUR);
      return (MagickTrue);
    }
    endian =
        CloneImage(mm, bits_per_pixel->endian.page.width,
                   bits_per_pixel->endian.page.height, MagickFalse, filename);
    endian->matte = MagickFalse;
    opt = endian;
  }
  opcode = TellBlob(mm);
  sc = MagickTrue;
  switch (repeat) {
  case Raw:
    sc = ReadPSDChannelRaw(opt, line->channels,
                           bits_per_pixel->channel_info[n].cmd, filename);
    break;
  case RLE: {
    MagickOffsetType *rec;
    rec = ReadPSDRLESizes(opt, line, opt->rows);
    if ((MagickOffsetType *)NULL == rec)
      ThrowBinaryException(ResourceLimitError, "MemoryAllocationFailed",
                           mm->filename);
    sc = ReadPSDChannelRLE(opt, line, bits_per_pixel->channel_info[n].cmd, rec,
                           filename);
    rec = (MagickOffsetType *)RelinquishMagickMemory(rec);
  } break;
  case ZipWithPrediction:
  case ZipWithoutPrediction:
#ifdef MAGICKCORE_ZLIB_DELEGATE sc = ReadPSDChannelZip(
        opt, bits_per_pixel->channels, bits_per_pixel->channel_info[n].cmd,
        repeat, bits_per_pixel->channel_info[n].size - 2, filename);
#else(void) ThrowMagickException(
        filename, GetMagickModule(), MissingDelegateWarning,
        "DelegateLibrarySupportNotBuiltIn", "'%s' (ZLIB)", mm->filename);
#endif break;
  default:
    (void)ThrowMagickException(filename, GetMagickModule(), TypeWarning,
                               "CompressionNotSupported", "'%.20g'",
                               (double)repeat);
    break;
  }
  SeekBlob(mm, opcode + bits_per_pixel->channel_info[n].size - 2, SEEK_SET);
  if (MagickFalse == sc) {
    if ((Image *)NULL != endian)
      DestroyImage(endian);
    ThrowBinaryException(CoderError, "UnableToDecompressImage", mm->filename);
  }
  bits_per_pixel->endian.mm = endian;
  return (sc);
}