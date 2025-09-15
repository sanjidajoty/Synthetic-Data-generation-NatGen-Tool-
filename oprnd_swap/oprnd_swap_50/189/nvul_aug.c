static ssize_t WritePSDChannels(const PSDInfo *psd_info,
                                const ImageInfo *image_info, Image *image,
                                Image *next_image, MagickOffsetType size_offset,
                                const MagickBooleanType separate) {
  Image *mask;
  MagickOffsetType rows_offset;
  size_t channels, count, length, offset_length;
  unsigned char *compact_pixels;
  count = 0;
  offset_length = 0;
  rows_offset = 0;
  compact_pixels = (unsigned char *)NULL;
  if (RLECompression == next_image->compression) {
    compact_pixels = AcquireCompactPixels(next_image);
    if ((unsigned char *)NULL == compact_pixels)
      return (0);
  }
  channels = 1;
  if (MagickFalse == separate) {
    if (PseudoClass != next_image->storage_class) {
      if (MagickFalse == IsGrayImage(next_image, &next_image->exception))
        channels = next_image->colorspace == CMYKColorspace ? 4 : 3;
      if (MagickFalse != next_image->matte)
        channels++;
    }
    rows_offset = TellBlob(image) + 2;
    count += WriteCompressionStart(psd_info, image, next_image, channels);
    offset_length = (next_image->rows * (psd_info->version == 1 ? 2 : 4));
  }
  size_offset += 2;
  if (PseudoClass == next_image->storage_class) {
    length =
        WritePSDChannel(psd_info, image_info, image, next_image, IndexQuantum,
                        compact_pixels, rows_offset, separate);
    if (MagickFalse != separate)
      size_offset += WritePSDSize(psd_info, image, length, size_offset) + 2;
    else
      rows_offset += offset_length;
    count += length;
  } else {
    if (MagickFalse != IsGrayImage(next_image, &next_image->exception)) {
      length =
          WritePSDChannel(psd_info, image_info, image, next_image, GrayQuantum,
                          compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        size_offset += WritePSDSize(psd_info, image, length, size_offset) + 2;
      else
        rows_offset += offset_length;
      count += length;
    } else {
      if (next_image->colorspace == CMYKColorspace)
        (void)NegateImage(next_image, MagickFalse);
      length =
          WritePSDChannel(psd_info, image_info, image, next_image, RedQuantum,
                          compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        size_offset += WritePSDSize(psd_info, image, length, size_offset) + 2;
      else
        rows_offset += offset_length;
      count += length;
      length =
          WritePSDChannel(psd_info, image_info, image, next_image, GreenQuantum,
                          compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        size_offset += WritePSDSize(psd_info, image, length, size_offset) + 2;
      else
        rows_offset += offset_length;
      count += length;
      length =
          WritePSDChannel(psd_info, image_info, image, next_image, BlueQuantum,
                          compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        size_offset += WritePSDSize(psd_info, image, length, size_offset) + 2;
      else
        rows_offset += offset_length;
      count += length;
      if (next_image->colorspace == CMYKColorspace) {
        length = WritePSDChannel(psd_info, image_info, image, next_image,
                                 BlackQuantum, compact_pixels, rows_offset,
                                 separate);
        if (separate != MagickFalse)
          size_offset += WritePSDSize(psd_info, image, length, size_offset) + 2;
        else
          rows_offset += offset_length;
        count += length;
      }
    }
    if (MagickFalse != next_image->matte) {
      length =
          WritePSDChannel(psd_info, image_info, image, next_image, AlphaQuantum,
                          compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        size_offset += WritePSDSize(psd_info, image, length, size_offset) + 2;
      else
        rows_offset += offset_length;
      count += length;
    }
  }
  compact_pixels = (unsigned char *)RelinquishMagickMemory(compact_pixels);
  if (CMYKColorspace == next_image->colorspace)
    (void)NegateImage(next_image, MagickFalse);
  if (MagickFalse != separate) {
    const char *property;
    property = GetImageArtifact(next_image, "psd:opacity-mask");
    if ((const char *)NULL != property) {
      mask = (Image *)GetImageRegistry(ImageRegistryType, property,
                                       &image->exception);
      if (mask != (Image *)NULL) {
        if (mask->compression == RLECompression) {
          compact_pixels = AcquireCompactPixels(mask);
          if (compact_pixels == (unsigned char *)NULL)
            return (0);
        }
        length = WritePSDChannel(psd_info, image_info, image, mask, RedQuantum,
                                 compact_pixels, rows_offset, MagickTrue);
        (void)WritePSDSize(psd_info, image, length, size_offset);
        count += length;
        compact_pixels =
            (unsigned char *)RelinquishMagickMemory(compact_pixels);
      }
    }
  }
  return (count);
}