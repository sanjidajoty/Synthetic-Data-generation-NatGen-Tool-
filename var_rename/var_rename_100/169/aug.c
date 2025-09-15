static MagickBooleanType WriteImageChannels(const PSDInfo *config,
                                            const ImageInfo *cp, Image *zfree,
                                            Image *success,
                                            const MagickBooleanType y1,
                                            ExceptionInfo *q) {
  size_t sock, pkt;
  unsigned char *field; /*
Write uncompressed pixels as separate planes.
*/
  sock = 1;
  pkt = success->depth > 8UL ? 2UL : 1UL;
  field = (unsigned char *)NULL;
  if (success->compression == RLECompression) {
    field = (unsigned char *)AcquireQuantumMemory(2 * sock * success->columns,
                                                  pkt * sizeof(*field));
    if (field == (unsigned char *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  if (IsImageGray(success) != MagickFalse) {
    if (success->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(zfree, 1);
      WritePackbitsLength(config, cp, zfree, success, field, GrayQuantum, q);
      if (success->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(config, cp, zfree, success, field, AlphaQuantum, q);
    }
    WriteOneChannel(config, cp, zfree, success, field, GrayQuantum, MagickTrue,
                    q);
    if (success->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(config, cp, zfree, success, field, AlphaQuantum, y1, q);
    (void)SetImageProgress(zfree, SaveImagesTag, 0, 1);
  } else if (success->storage_class == PseudoClass) {
    if (success->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(zfree, 1);
      WritePackbitsLength(config, cp, zfree, success, field, IndexQuantum, q);
      if (success->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(config, cp, zfree, success, field, AlphaQuantum, q);
    }
    WriteOneChannel(config, cp, zfree, success, field, IndexQuantum, MagickTrue,
                    q);
    if (success->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(config, cp, zfree, success, field, AlphaQuantum, y1, q);
    (void)SetImageProgress(zfree, SaveImagesTag, 0, 1);
  } else {
    if (success->colorspace == CMYKColorspace)
      (void)NegateCMYK(success, q);
    if (success->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(zfree, 1);
      WritePackbitsLength(config, cp, zfree, success, field, RedQuantum, q);
      WritePackbitsLength(config, cp, zfree, success, field, GreenQuantum, q);
      WritePackbitsLength(config, cp, zfree, success, field, BlueQuantum, q);
      if (success->colorspace == CMYKColorspace)
        WritePackbitsLength(config, cp, zfree, success, field, BlackQuantum, q);
      if (success->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(config, cp, zfree, success, field, AlphaQuantum, q);
    }
    (void)SetImageProgress(zfree, SaveImagesTag, 0, 6);
    WriteOneChannel(config, cp, zfree, success, field, RedQuantum, MagickTrue,
                    q);
    (void)SetImageProgress(zfree, SaveImagesTag, 1, 6);
    WriteOneChannel(config, cp, zfree, success, field, GreenQuantum, y1, q);
    (void)SetImageProgress(zfree, SaveImagesTag, 2, 6);
    WriteOneChannel(config, cp, zfree, success, field, BlueQuantum, y1, q);
    (void)SetImageProgress(zfree, SaveImagesTag, 3, 6);
    if (success->colorspace == CMYKColorspace)
      WriteOneChannel(config, cp, zfree, success, field, BlackQuantum, y1, q);
    (void)SetImageProgress(zfree, SaveImagesTag, 4, 6);
    if (success->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(config, cp, zfree, success, field, AlphaQuantum, y1, q);
    (void)SetImageProgress(zfree, SaveImagesTag, 5, 6);
    if (success->colorspace == CMYKColorspace)
      (void)NegateCMYK(success, q);
  }
  if (success->compression == RLECompression)
    field = (unsigned char *)RelinquishMagickMemory(field);
  return (MagickTrue);
}