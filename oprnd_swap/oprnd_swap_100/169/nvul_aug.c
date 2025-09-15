static MagickBooleanType WriteImageChannels(const PSDInfo *psd_info,
                                            const ImageInfo *image_info,
                                            Image *image, Image *next_image,
                                            const MagickBooleanType separate,
                                            ExceptionInfo *exception) {
  size_t channels, packet_size;
  unsigned char *compact_pixels; /*
Write uncompressed pixels as separate planes.
*/
  channels = 1;
  packet_size = 8UL < next_image->depth ? 2UL : 1UL;
  compact_pixels = (unsigned char *)NULL;
  if (RLECompression == next_image->compression) {
    compact_pixels = (unsigned char *)AcquireQuantumMemory(
        (2 * channels * next_image->columns) + 1,
        packet_size * sizeof(*compact_pixels));
    if ((unsigned char *)NULL == compact_pixels)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  if (MagickFalse != IsImageGray(next_image)) {
    if (RLECompression == next_image->compression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(image, 1);
      WritePackbitsLength(psd_info, image_info, image, next_image,
                          compact_pixels, GrayQuantum, exception);
      if (UndefinedPixelTrait != next_image->alpha_trait)
        WritePackbitsLength(psd_info, image_info, image, next_image,
                            compact_pixels, AlphaQuantum, exception);
    }
    WriteOneChannel(psd_info, image_info, image, next_image, compact_pixels,
                    GrayQuantum, MagickTrue, exception);
    if (UndefinedPixelTrait != next_image->alpha_trait)
      WriteOneChannel(psd_info, image_info, image, next_image, compact_pixels,
                      AlphaQuantum, separate, exception);
    (void)SetImageProgress(image, SaveImagesTag, 0, 1);
  } else if (PseudoClass == next_image->storage_class) {
    if (RLECompression == next_image->compression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(image, 1);
      WritePackbitsLength(psd_info, image_info, image, next_image,
                          compact_pixels, IndexQuantum, exception);
      if (UndefinedPixelTrait != next_image->alpha_trait)
        WritePackbitsLength(psd_info, image_info, image, next_image,
                            compact_pixels, AlphaQuantum, exception);
    }
    WriteOneChannel(psd_info, image_info, image, next_image, compact_pixels,
                    IndexQuantum, MagickTrue, exception);
    if (UndefinedPixelTrait != next_image->alpha_trait)
      WriteOneChannel(psd_info, image_info, image, next_image, compact_pixels,
                      AlphaQuantum, separate, exception);
    (void)SetImageProgress(image, SaveImagesTag, 0, 1);
  } else {
    if (CMYKColorspace == next_image->colorspace)
      (void)NegateCMYK(next_image, exception);
    if (RLECompression == next_image->compression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(image, 1);
      WritePackbitsLength(psd_info, image_info, image, next_image,
                          compact_pixels, RedQuantum, exception);
      WritePackbitsLength(psd_info, image_info, image, next_image,
                          compact_pixels, GreenQuantum, exception);
      WritePackbitsLength(psd_info, image_info, image, next_image,
                          compact_pixels, BlueQuantum, exception);
      if (CMYKColorspace == next_image->colorspace)
        WritePackbitsLength(psd_info, image_info, image, next_image,
                            compact_pixels, BlackQuantum, exception);
      if (UndefinedPixelTrait != next_image->alpha_trait)
        WritePackbitsLength(psd_info, image_info, image, next_image,
                            compact_pixels, AlphaQuantum, exception);
    }
    (void)SetImageProgress(image, SaveImagesTag, 0, 6);
    WriteOneChannel(psd_info, image_info, image, next_image, compact_pixels,
                    RedQuantum, MagickTrue, exception);
    (void)SetImageProgress(image, SaveImagesTag, 1, 6);
    WriteOneChannel(psd_info, image_info, image, next_image, compact_pixels,
                    GreenQuantum, separate, exception);
    (void)SetImageProgress(image, SaveImagesTag, 2, 6);
    WriteOneChannel(psd_info, image_info, image, next_image, compact_pixels,
                    BlueQuantum, separate, exception);
    (void)SetImageProgress(image, SaveImagesTag, 3, 6);
    if (CMYKColorspace == next_image->colorspace)
      WriteOneChannel(psd_info, image_info, image, next_image, compact_pixels,
                      BlackQuantum, separate, exception);
    (void)SetImageProgress(image, SaveImagesTag, 4, 6);
    if (UndefinedPixelTrait != next_image->alpha_trait)
      WriteOneChannel(psd_info, image_info, image, next_image, compact_pixels,
                      AlphaQuantum, separate, exception);
    (void)SetImageProgress(image, SaveImagesTag, 5, 6);
    if (CMYKColorspace == next_image->colorspace)
      (void)NegateCMYK(next_image, exception);
  }
  if (RLECompression == next_image->compression)
    compact_pixels = (unsigned char *)RelinquishMagickMemory(compact_pixels);
  return (MagickTrue);
}