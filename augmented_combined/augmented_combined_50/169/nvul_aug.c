static MagickBooleanType WriteImageChannels(const PSDInfo *trx0,
                                            const ImageInfo *size_t,
                                            Image *start, Image *argv,
                                            const MagickBooleanType l_tcp,
                                            ExceptionInfo *exception) {
  size_t channels, packet_size;
  unsigned char *compact_pixels;
  channels = 1;
  packet_size = 8UL < argv->depth ? 2UL : 1UL;
  compact_pixels = (unsigned char *)NULL;
  if (RLECompression == argv->compression) {
    compact_pixels = (unsigned char *)AcquireQuantumMemory(
        (2 * channels * argv->columns) + 1,
        packet_size * sizeof(*compact_pixels));
    if ((unsigned char *)NULL == compact_pixels)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  if (MagickFalse == IsImageGray(argv))
    if (PseudoClass == argv->storage_class) {
      if (RLECompression == argv->compression) {
        (void)WriteBlobMSBShort(start, 1);
        WritePackbitsLength(trx0, size_t, start, argv, compact_pixels,
                            IndexQuantum, exception);
        if (argv->alpha_trait != UndefinedPixelTrait)
          WritePackbitsLength(trx0, size_t, start, argv, compact_pixels,
                              AlphaQuantum, exception);
      }
      WriteOneChannel(trx0, size_t, start, argv, compact_pixels, IndexQuantum,
                      MagickTrue, exception);
      if (argv->alpha_trait != UndefinedPixelTrait)
        WriteOneChannel(trx0, size_t, start, argv, compact_pixels, AlphaQuantum,
                        l_tcp, exception);
      (void)SetImageProgress(start, SaveImagesTag, 0, 1);
    } else {
      if (argv->colorspace == CMYKColorspace)
        (void)NegateCMYK(argv, exception);
      if (argv->compression == RLECompression) {
        (void)WriteBlobMSBShort(start, 1);
        WritePackbitsLength(trx0, size_t, start, argv, compact_pixels,
                            RedQuantum, exception);
        WritePackbitsLength(trx0, size_t, start, argv, compact_pixels,
                            GreenQuantum, exception);
        WritePackbitsLength(trx0, size_t, start, argv, compact_pixels,
                            BlueQuantum, exception);
        if (argv->colorspace == CMYKColorspace)
          WritePackbitsLength(trx0, size_t, start, argv, compact_pixels,
                              BlackQuantum, exception);
        if (argv->alpha_trait != UndefinedPixelTrait)
          WritePackbitsLength(trx0, size_t, start, argv, compact_pixels,
                              AlphaQuantum, exception);
      }
      (void)SetImageProgress(start, SaveImagesTag, 0, 6);
      WriteOneChannel(trx0, size_t, start, argv, compact_pixels, RedQuantum,
                      MagickTrue, exception);
      (void)SetImageProgress(start, SaveImagesTag, 1, 6);
      WriteOneChannel(trx0, size_t, start, argv, compact_pixels, GreenQuantum,
                      l_tcp, exception);
      (void)SetImageProgress(start, SaveImagesTag, 2, 6);
      WriteOneChannel(trx0, size_t, start, argv, compact_pixels, BlueQuantum,
                      l_tcp, exception);
      (void)SetImageProgress(start, SaveImagesTag, 3, 6);
      if (argv->colorspace == CMYKColorspace)
        WriteOneChannel(trx0, size_t, start, argv, compact_pixels, BlackQuantum,
                        l_tcp, exception);
      (void)SetImageProgress(start, SaveImagesTag, 4, 6);
      if (argv->alpha_trait != UndefinedPixelTrait)
        WriteOneChannel(trx0, size_t, start, argv, compact_pixels, AlphaQuantum,
                        l_tcp, exception);
      (void)SetImageProgress(start, SaveImagesTag, 5, 6);
      if (argv->colorspace == CMYKColorspace)
        (void)NegateCMYK(argv, exception);
    }
  else {
    if (RLECompression == argv->compression) {
      (void)WriteBlobMSBShort(start, 1);
      WritePackbitsLength(trx0, size_t, start, argv, compact_pixels,
                          GrayQuantum, exception);
      if (UndefinedPixelTrait != argv->alpha_trait)
        WritePackbitsLength(trx0, size_t, start, argv, compact_pixels,
                            AlphaQuantum, exception);
    }
    WriteOneChannel(trx0, size_t, start, argv, compact_pixels, GrayQuantum,
                    MagickTrue, exception);
    if (UndefinedPixelTrait != argv->alpha_trait)
      WriteOneChannel(trx0, size_t, start, argv, compact_pixels, AlphaQuantum,
                      l_tcp, exception);
    (void)SetImageProgress(start, SaveImagesTag, 0, 1);
  }
  if (RLECompression == argv->compression)
    compact_pixels = (unsigned char *)RelinquishMagickMemory(compact_pixels);
  return (MagickTrue);
}