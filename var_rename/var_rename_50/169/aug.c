static MagickBooleanType WriteImageChannels(const PSDInfo *sdb_verdef,
                                            const ImageInfo *pixel_info,
                                            Image *image, Image *next_image,
                                            const MagickBooleanType separate,
                                            ExceptionInfo *ses) {
  size_t ic, bit;
  unsigned char *compact_pixels; /*
Write uncompressed pixels as separate planes.
*/
  ic = 1;
  bit = next_image->depth > 8UL ? 2UL : 1UL;
  compact_pixels = (unsigned char *)NULL;
  if (next_image->compression == RLECompression) {
    compact_pixels = (unsigned char *)AcquireQuantumMemory(
        2 * ic * next_image->columns, bit * sizeof(*compact_pixels));
    if (compact_pixels == (unsigned char *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  if (IsImageGray(next_image) != MagickFalse) {
    if (next_image->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(image, 1);
      WritePackbitsLength(sdb_verdef, pixel_info, image, next_image,
                          compact_pixels, GrayQuantum, ses);
      if (next_image->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(sdb_verdef, pixel_info, image, next_image,
                            compact_pixels, AlphaQuantum, ses);
    }
    WriteOneChannel(sdb_verdef, pixel_info, image, next_image, compact_pixels,
                    GrayQuantum, MagickTrue, ses);
    if (next_image->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(sdb_verdef, pixel_info, image, next_image, compact_pixels,
                      AlphaQuantum, separate, ses);
    (void)SetImageProgress(image, SaveImagesTag, 0, 1);
  } else if (next_image->storage_class == PseudoClass) {
    if (next_image->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(image, 1);
      WritePackbitsLength(sdb_verdef, pixel_info, image, next_image,
                          compact_pixels, IndexQuantum, ses);
      if (next_image->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(sdb_verdef, pixel_info, image, next_image,
                            compact_pixels, AlphaQuantum, ses);
    }
    WriteOneChannel(sdb_verdef, pixel_info, image, next_image, compact_pixels,
                    IndexQuantum, MagickTrue, ses);
    if (next_image->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(sdb_verdef, pixel_info, image, next_image, compact_pixels,
                      AlphaQuantum, separate, ses);
    (void)SetImageProgress(image, SaveImagesTag, 0, 1);
  } else {
    if (next_image->colorspace == CMYKColorspace)
      (void)NegateCMYK(next_image, ses);
    if (next_image->compression == RLECompression) { /*
Packbits compression.
*/
      (void)WriteBlobMSBShort(image, 1);
      WritePackbitsLength(sdb_verdef, pixel_info, image, next_image,
                          compact_pixels, RedQuantum, ses);
      WritePackbitsLength(sdb_verdef, pixel_info, image, next_image,
                          compact_pixels, GreenQuantum, ses);
      WritePackbitsLength(sdb_verdef, pixel_info, image, next_image,
                          compact_pixels, BlueQuantum, ses);
      if (next_image->colorspace == CMYKColorspace)
        WritePackbitsLength(sdb_verdef, pixel_info, image, next_image,
                            compact_pixels, BlackQuantum, ses);
      if (next_image->alpha_trait != UndefinedPixelTrait)
        WritePackbitsLength(sdb_verdef, pixel_info, image, next_image,
                            compact_pixels, AlphaQuantum, ses);
    }
    (void)SetImageProgress(image, SaveImagesTag, 0, 6);
    WriteOneChannel(sdb_verdef, pixel_info, image, next_image, compact_pixels,
                    RedQuantum, MagickTrue, ses);
    (void)SetImageProgress(image, SaveImagesTag, 1, 6);
    WriteOneChannel(sdb_verdef, pixel_info, image, next_image, compact_pixels,
                    GreenQuantum, separate, ses);
    (void)SetImageProgress(image, SaveImagesTag, 2, 6);
    WriteOneChannel(sdb_verdef, pixel_info, image, next_image, compact_pixels,
                    BlueQuantum, separate, ses);
    (void)SetImageProgress(image, SaveImagesTag, 3, 6);
    if (next_image->colorspace == CMYKColorspace)
      WriteOneChannel(sdb_verdef, pixel_info, image, next_image, compact_pixels,
                      BlackQuantum, separate, ses);
    (void)SetImageProgress(image, SaveImagesTag, 4, 6);
    if (next_image->alpha_trait != UndefinedPixelTrait)
      WriteOneChannel(sdb_verdef, pixel_info, image, next_image, compact_pixels,
                      AlphaQuantum, separate, ses);
    (void)SetImageProgress(image, SaveImagesTag, 5, 6);
    if (next_image->colorspace == CMYKColorspace)
      (void)NegateCMYK(next_image, ses);
  }
  if (next_image->compression == RLECompression)
    compact_pixels = (unsigned char *)RelinquishMagickMemory(compact_pixels);
  return (MagickTrue);
}