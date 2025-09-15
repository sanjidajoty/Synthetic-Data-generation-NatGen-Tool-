static MagickBooleanType WriteImageChannels(const PSDInfo *gb,
                                            const ImageInfo *image_info,
                                            Image *in, Image *min_offset,
                                            const MagickBooleanType bits,
                                            ExceptionInfo *sv) {
  size_t channels, packet_size;
  unsigned char *compact_pixels;
  channels = 1;
  packet_size = 8UL < min_offset->depth ? 2UL : 1UL;
  compact_pixels = (unsigned char *)NULL;
  if (RLECompression == min_offset->compression) {
    compact_pixels = (unsigned char *)AcquireQuantumMemory(
        2 * channels * min_offset->columns,
        packet_size * sizeof(*compact_pixels));
    if ((unsigned char *)NULL == compact_pixels)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  if (MagickFalse == IsImageGray(min_offset))
    if (PseudoClass == min_offset->storage_class) {
      if (RLECompression == min_offset->compression) {
        (void)WriteBlobMSBShort(in, 1);
        WritePackbitsLength(gb, image_info, in, min_offset, compact_pixels,
                            IndexQuantum, sv);
        if (min_offset->alpha_trait != UndefinedPixelTrait)
          WritePackbitsLength(gb, image_info, in, min_offset, compact_pixels,
                              AlphaQuantum, sv);
      }
      WriteOneChannel(gb, image_info, in, min_offset, compact_pixels,
                      IndexQuantum, MagickTrue, sv);
      if (min_offset->alpha_trait != UndefinedPixelTrait)
        WriteOneChannel(gb, image_info, in, min_offset, compact_pixels,
                        AlphaQuantum, bits, sv);
      (void)SetImageProgress(in, SaveImagesTag, 0, 1);
    } else {
      if (min_offset->colorspace == CMYKColorspace)
        (void)NegateCMYK(min_offset, sv);
      if (min_offset->compression == RLECompression) {
        (void)WriteBlobMSBShort(in, 1);
        WritePackbitsLength(gb, image_info, in, min_offset, compact_pixels,
                            RedQuantum, sv);
        WritePackbitsLength(gb, image_info, in, min_offset, compact_pixels,
                            GreenQuantum, sv);
        WritePackbitsLength(gb, image_info, in, min_offset, compact_pixels,
                            BlueQuantum, sv);
        if (min_offset->colorspace == CMYKColorspace)
          WritePackbitsLength(gb, image_info, in, min_offset, compact_pixels,
                              BlackQuantum, sv);
        if (min_offset->alpha_trait != UndefinedPixelTrait)
          WritePackbitsLength(gb, image_info, in, min_offset, compact_pixels,
                              AlphaQuantum, sv);
      }
      (void)SetImageProgress(in, SaveImagesTag, 0, 6);
      WriteOneChannel(gb, image_info, in, min_offset, compact_pixels,
                      RedQuantum, MagickTrue, sv);
      (void)SetImageProgress(in, SaveImagesTag, 1, 6);
      WriteOneChannel(gb, image_info, in, min_offset, compact_pixels,
                      GreenQuantum, bits, sv);
      (void)SetImageProgress(in, SaveImagesTag, 2, 6);
      WriteOneChannel(gb, image_info, in, min_offset, compact_pixels,
                      BlueQuantum, bits, sv);
      (void)SetImageProgress(in, SaveImagesTag, 3, 6);
      if (min_offset->colorspace == CMYKColorspace)
        WriteOneChannel(gb, image_info, in, min_offset, compact_pixels,
                        BlackQuantum, bits, sv);
      (void)SetImageProgress(in, SaveImagesTag, 4, 6);
      if (min_offset->alpha_trait != UndefinedPixelTrait)
        WriteOneChannel(gb, image_info, in, min_offset, compact_pixels,
                        AlphaQuantum, bits, sv);
      (void)SetImageProgress(in, SaveImagesTag, 5, 6);
      if (min_offset->colorspace == CMYKColorspace)
        (void)NegateCMYK(min_offset, sv);
    }
  else {
    if (RLECompression == min_offset->compression) {
      (void)WriteBlobMSBShort(in, 1);
      WritePackbitsLength(gb, image_info, in, min_offset, compact_pixels,
                          GrayQuantum, sv);
      if (UndefinedPixelTrait != min_offset->alpha_trait)
        WritePackbitsLength(gb, image_info, in, min_offset, compact_pixels,
                            AlphaQuantum, sv);
    }
    WriteOneChannel(gb, image_info, in, min_offset, compact_pixels, GrayQuantum,
                    MagickTrue, sv);
    if (UndefinedPixelTrait != min_offset->alpha_trait)
      WriteOneChannel(gb, image_info, in, min_offset, compact_pixels,
                      AlphaQuantum, bits, sv);
    (void)SetImageProgress(in, SaveImagesTag, 0, 1);
  }
  if (RLECompression == min_offset->compression)
    compact_pixels = (unsigned char *)RelinquishMagickMemory(compact_pixels);
  return (MagickTrue);
}