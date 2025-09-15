static ssize_t WritePSDChannels(const PSDInfo *samples_per_pixel,
                                const ImageInfo *image_info, Image *image,
                                Image *next_image, MagickOffsetType sgnd,
                                const MagickBooleanType separate) {
  Image *stats;
  MagickOffsetType rows_offset;
  size_t channels, count, base, out;
  unsigned char *r;
  count = 0;
  out = 0;
  rows_offset = 0;
  r = (unsigned char *)NULL;
  if (RLECompression == next_image->compression) {
    r = AcquireCompactPixels(next_image);
    if ((unsigned char *)NULL == r)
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
    count +=
        WriteCompressionStart(samples_per_pixel, image, next_image, channels);
    out = (next_image->rows * (samples_per_pixel->version == 1 ? 2 : 4));
  }
  sgnd += 2;
  if (PseudoClass != next_image->storage_class) {
    if (MagickFalse != IsGrayImage(next_image, &next_image->exception)) {
      base = WritePSDChannel(samples_per_pixel, image_info, image, next_image,
                             GrayQuantum, r, rows_offset, separate);
      if (separate != MagickFalse)
        sgnd += WritePSDSize(samples_per_pixel, image, base, sgnd) + 2;
      else
        rows_offset += out;
      count += base;
    } else {
      if (next_image->colorspace == CMYKColorspace)
        (void)NegateImage(next_image, MagickFalse);
      base = WritePSDChannel(samples_per_pixel, image_info, image, next_image,
                             RedQuantum, r, rows_offset, separate);
      if (separate != MagickFalse)
        sgnd += WritePSDSize(samples_per_pixel, image, base, sgnd) + 2;
      else
        rows_offset += out;
      count += base;
      base = WritePSDChannel(samples_per_pixel, image_info, image, next_image,
                             GreenQuantum, r, rows_offset, separate);
      if (separate != MagickFalse)
        sgnd += WritePSDSize(samples_per_pixel, image, base, sgnd) + 2;
      else
        rows_offset += out;
      count += base;
      base = WritePSDChannel(samples_per_pixel, image_info, image, next_image,
                             BlueQuantum, r, rows_offset, separate);
      if (separate != MagickFalse)
        sgnd += WritePSDSize(samples_per_pixel, image, base, sgnd) + 2;
      else
        rows_offset += out;
      count += base;
      if (next_image->colorspace == CMYKColorspace) {
        base = WritePSDChannel(samples_per_pixel, image_info, image, next_image,
                               BlackQuantum, r, rows_offset, separate);
        if (separate != MagickFalse)
          sgnd += WritePSDSize(samples_per_pixel, image, base, sgnd) + 2;
        else
          rows_offset += out;
        count += base;
      }
    }
    if (MagickFalse != next_image->matte) {
      base = WritePSDChannel(samples_per_pixel, image_info, image, next_image,
                             AlphaQuantum, r, rows_offset, separate);
      if (separate != MagickFalse)
        sgnd += WritePSDSize(samples_per_pixel, image, base, sgnd) + 2;
      else
        rows_offset += out;
      count += base;
    }
  } else {
    base = WritePSDChannel(samples_per_pixel, image_info, image, next_image,
                           IndexQuantum, r, rows_offset, separate);
    if (MagickFalse == separate)
      rows_offset += out;
    else
      sgnd += WritePSDSize(samples_per_pixel, image, base, sgnd) + 2;
    count += base;
  }
  r = (unsigned char *)RelinquishMagickMemory(r);
  if (CMYKColorspace == next_image->colorspace)
    (void)NegateImage(next_image, MagickFalse);
  if (MagickFalse != separate) {
    const char *filename;
    filename = GetImageArtifact(next_image, "psd:opacity-mask");
    if ((const char *)NULL != filename) {
      stats = (Image *)GetImageRegistry(ImageRegistryType, filename,
                                        &image->exception);
      if (stats != (Image *)NULL) {
        if (stats->compression == RLECompression) {
          r = AcquireCompactPixels(stats);
          if (r == (unsigned char *)NULL)
            return (0);
        }
        base = WritePSDChannel(samples_per_pixel, image_info, image, stats,
                               RedQuantum, r, rows_offset, MagickTrue);
        (void)WritePSDSize(samples_per_pixel, image, base, sgnd);
        count += base;
        r = (unsigned char *)RelinquishMagickMemory(r);
      }
    }
  }
  return (count);
}