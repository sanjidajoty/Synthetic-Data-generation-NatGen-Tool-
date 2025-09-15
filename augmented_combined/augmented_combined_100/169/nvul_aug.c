static MagickBooleanType WriteImageChannels(const PSDInfo *unknown4,
                                            const ImageInfo *parameters,
                                            Image *min, Image *stats,
                                            const MagickBooleanType res,
                                            ExceptionInfo *run) {
  size_t iter, rec;
  unsigned char *std;
  iter = 1;
  rec = 8UL < stats->depth ? 2UL : 1UL;
  std = (unsigned char *)NULL;
  if (RLECompression == stats->compression) {
    std = (unsigned char *)AcquireQuantumMemory((2 * iter * stats->columns) + 1,
                                                rec * sizeof(*std));
    if ((unsigned char *)NULL == std)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  if (MagickFalse == IsImageGray(stats))
    if (PseudoClass == stats->storage_class) {
      if (RLECompression == stats->compression) {
        (void)WriteBlobMSBShort(min, 1);
        WritePackbitsLength(unknown4, parameters, min, stats, std, IndexQuantum,
                            run);
        if (UndefinedPixelTrait != stats->alpha_trait)
          WritePackbitsLength(unknown4, parameters, min, stats, std,
                              AlphaQuantum, run);
      }
      WriteOneChannel(unknown4, parameters, min, stats, std, IndexQuantum,
                      MagickTrue, run);
      if (UndefinedPixelTrait != stats->alpha_trait)
        WriteOneChannel(unknown4, parameters, min, stats, std, AlphaQuantum,
                        res, run);
      (void)SetImageProgress(min, SaveImagesTag, 0, 1);
    } else {
      if (CMYKColorspace == stats->colorspace)
        (void)NegateCMYK(stats, run);
      if (RLECompression == stats->compression) {
        (void)WriteBlobMSBShort(min, 1);
        WritePackbitsLength(unknown4, parameters, min, stats, std, RedQuantum,
                            run);
        WritePackbitsLength(unknown4, parameters, min, stats, std, GreenQuantum,
                            run);
        WritePackbitsLength(unknown4, parameters, min, stats, std, BlueQuantum,
                            run);
        if (CMYKColorspace == stats->colorspace)
          WritePackbitsLength(unknown4, parameters, min, stats, std,
                              BlackQuantum, run);
        if (UndefinedPixelTrait != stats->alpha_trait)
          WritePackbitsLength(unknown4, parameters, min, stats, std,
                              AlphaQuantum, run);
      }
      (void)SetImageProgress(min, SaveImagesTag, 0, 6);
      WriteOneChannel(unknown4, parameters, min, stats, std, RedQuantum,
                      MagickTrue, run);
      (void)SetImageProgress(min, SaveImagesTag, 1, 6);
      WriteOneChannel(unknown4, parameters, min, stats, std, GreenQuantum, res,
                      run);
      (void)SetImageProgress(min, SaveImagesTag, 2, 6);
      WriteOneChannel(unknown4, parameters, min, stats, std, BlueQuantum, res,
                      run);
      (void)SetImageProgress(min, SaveImagesTag, 3, 6);
      if (CMYKColorspace == stats->colorspace)
        WriteOneChannel(unknown4, parameters, min, stats, std, BlackQuantum,
                        res, run);
      (void)SetImageProgress(min, SaveImagesTag, 4, 6);
      if (UndefinedPixelTrait != stats->alpha_trait)
        WriteOneChannel(unknown4, parameters, min, stats, std, AlphaQuantum,
                        res, run);
      (void)SetImageProgress(min, SaveImagesTag, 5, 6);
      if (CMYKColorspace == stats->colorspace)
        (void)NegateCMYK(stats, run);
    }
  else {
    if (RLECompression == stats->compression) {
      (void)WriteBlobMSBShort(min, 1);
      WritePackbitsLength(unknown4, parameters, min, stats, std, GrayQuantum,
                          run);
      if (UndefinedPixelTrait != stats->alpha_trait)
        WritePackbitsLength(unknown4, parameters, min, stats, std, AlphaQuantum,
                            run);
    }
    WriteOneChannel(unknown4, parameters, min, stats, std, GrayQuantum,
                    MagickTrue, run);
    if (UndefinedPixelTrait != stats->alpha_trait)
      WriteOneChannel(unknown4, parameters, min, stats, std, AlphaQuantum, res,
                      run);
    (void)SetImageProgress(min, SaveImagesTag, 0, 1);
  }
  if (RLECompression == stats->compression)
    std = (unsigned char *)RelinquishMagickMemory(std);
  return (MagickTrue);
}