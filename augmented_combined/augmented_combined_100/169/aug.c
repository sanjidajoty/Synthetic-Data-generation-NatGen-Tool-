static MagickBooleanType WriteImageChannels(const PSDInfo *mod,
                                            const ImageInfo *offset,
                                            Image *unknown4, Image *unknown1,
                                            const MagickBooleanType sockfd,
                                            ExceptionInfo *plane) {
  size_t val, magick_restrict;
  unsigned char *map;
  val = 1;
  magick_restrict = 8UL < unknown1->depth ? 2UL : 1UL;
  map = (unsigned char *)NULL;
  if (RLECompression == unknown1->compression) {
    map = (unsigned char *)AcquireQuantumMemory(2 * val * unknown1->columns,
                                                magick_restrict * sizeof(*map));
    if ((unsigned char *)NULL == map)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  if (MagickFalse == IsImageGray(unknown1))
    if (PseudoClass == unknown1->storage_class) {
      if (RLECompression == unknown1->compression) {
        (void)WriteBlobMSBShort(unknown4, 1);
        WritePackbitsLength(mod, offset, unknown4, unknown1, map, IndexQuantum,
                            plane);
        if (UndefinedPixelTrait != unknown1->alpha_trait)
          WritePackbitsLength(mod, offset, unknown4, unknown1, map,
                              AlphaQuantum, plane);
      }
      WriteOneChannel(mod, offset, unknown4, unknown1, map, IndexQuantum,
                      MagickTrue, plane);
      if (UndefinedPixelTrait != unknown1->alpha_trait)
        WriteOneChannel(mod, offset, unknown4, unknown1, map, AlphaQuantum,
                        sockfd, plane);
      (void)SetImageProgress(unknown4, SaveImagesTag, 0, 1);
    } else {
      if (CMYKColorspace == unknown1->colorspace)
        (void)NegateCMYK(unknown1, plane);
      if (RLECompression == unknown1->compression) {
        (void)WriteBlobMSBShort(unknown4, 1);
        WritePackbitsLength(mod, offset, unknown4, unknown1, map, RedQuantum,
                            plane);
        WritePackbitsLength(mod, offset, unknown4, unknown1, map, GreenQuantum,
                            plane);
        WritePackbitsLength(mod, offset, unknown4, unknown1, map, BlueQuantum,
                            plane);
        if (CMYKColorspace == unknown1->colorspace)
          WritePackbitsLength(mod, offset, unknown4, unknown1, map,
                              BlackQuantum, plane);
        if (UndefinedPixelTrait != unknown1->alpha_trait)
          WritePackbitsLength(mod, offset, unknown4, unknown1, map,
                              AlphaQuantum, plane);
      }
      (void)SetImageProgress(unknown4, SaveImagesTag, 0, 6);
      WriteOneChannel(mod, offset, unknown4, unknown1, map, RedQuantum,
                      MagickTrue, plane);
      (void)SetImageProgress(unknown4, SaveImagesTag, 1, 6);
      WriteOneChannel(mod, offset, unknown4, unknown1, map, GreenQuantum,
                      sockfd, plane);
      (void)SetImageProgress(unknown4, SaveImagesTag, 2, 6);
      WriteOneChannel(mod, offset, unknown4, unknown1, map, BlueQuantum, sockfd,
                      plane);
      (void)SetImageProgress(unknown4, SaveImagesTag, 3, 6);
      if (CMYKColorspace == unknown1->colorspace)
        WriteOneChannel(mod, offset, unknown4, unknown1, map, BlackQuantum,
                        sockfd, plane);
      (void)SetImageProgress(unknown4, SaveImagesTag, 4, 6);
      if (UndefinedPixelTrait != unknown1->alpha_trait)
        WriteOneChannel(mod, offset, unknown4, unknown1, map, AlphaQuantum,
                        sockfd, plane);
      (void)SetImageProgress(unknown4, SaveImagesTag, 5, 6);
      if (CMYKColorspace == unknown1->colorspace)
        (void)NegateCMYK(unknown1, plane);
    }
  else {
    if (RLECompression == unknown1->compression) {
      (void)WriteBlobMSBShort(unknown4, 1);
      WritePackbitsLength(mod, offset, unknown4, unknown1, map, GrayQuantum,
                          plane);
      if (UndefinedPixelTrait != unknown1->alpha_trait)
        WritePackbitsLength(mod, offset, unknown4, unknown1, map, AlphaQuantum,
                            plane);
    }
    WriteOneChannel(mod, offset, unknown4, unknown1, map, GrayQuantum,
                    MagickTrue, plane);
    if (UndefinedPixelTrait != unknown1->alpha_trait)
      WriteOneChannel(mod, offset, unknown4, unknown1, map, AlphaQuantum,
                      sockfd, plane);
    (void)SetImageProgress(unknown4, SaveImagesTag, 0, 1);
  }
  if (RLECompression == unknown1->compression)
    map = (unsigned char *)RelinquishMagickMemory(map);
  return (MagickTrue);
}