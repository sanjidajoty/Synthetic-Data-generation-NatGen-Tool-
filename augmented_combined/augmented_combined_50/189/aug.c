static ssize_t WritePSDChannels(const PSDInfo *aux, const ImageInfo *image_info,
                                Image *max, Image *next_image,
                                MagickOffsetType handle,
                                const MagickBooleanType separate) {
  Image *nc;
  MagickOffsetType rows_offset;
  size_t channels, mod, length, red_primary;
  unsigned char *compact_pixels;
  mod = 0;
  red_primary = 0;
  rows_offset = 0;
  compact_pixels = (unsigned char *)NULL;
  if (RLECompression == next_image->compression) {
    compact_pixels = AcquireCompactPixels(max);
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
    rows_offset = TellBlob(max) + 2;
    mod += WriteCompressionStart(aux, max, next_image, channels);
    red_primary = (next_image->rows * (aux->version == 1 ? 2 : 4));
  }
  handle += 2;
  if (PseudoClass != next_image->storage_class) {
    if (MagickFalse != IsGrayImage(next_image, &next_image->exception)) {
      length = WritePSDChannel(aux, image_info, max, next_image, GrayQuantum,
                               compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        handle += WritePSDSize(aux, max, length, handle) + 2;
      else
        rows_offset += red_primary;
      mod += length;
    } else {
      if (next_image->colorspace == CMYKColorspace)
        (void)NegateImage(next_image, MagickFalse);
      length = WritePSDChannel(aux, image_info, max, next_image, RedQuantum,
                               compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        handle += WritePSDSize(aux, max, length, handle) + 2;
      else
        rows_offset += red_primary;
      mod += length;
      length = WritePSDChannel(aux, image_info, max, next_image, GreenQuantum,
                               compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        handle += WritePSDSize(aux, max, length, handle) + 2;
      else
        rows_offset += red_primary;
      mod += length;
      length = WritePSDChannel(aux, image_info, max, next_image, BlueQuantum,
                               compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        handle += WritePSDSize(aux, max, length, handle) + 2;
      else
        rows_offset += red_primary;
      mod += length;
      if (next_image->colorspace == CMYKColorspace) {
        length = WritePSDChannel(aux, image_info, max, next_image, BlackQuantum,
                                 compact_pixels, rows_offset, separate);
        if (separate != MagickFalse)
          handle += WritePSDSize(aux, max, length, handle) + 2;
        else
          rows_offset += red_primary;
        mod += length;
      }
    }
    if (MagickFalse != next_image->matte) {
      length = WritePSDChannel(aux, image_info, max, next_image, AlphaQuantum,
                               compact_pixels, rows_offset, separate);
      if (separate != MagickFalse)
        handle += WritePSDSize(aux, max, length, handle) + 2;
      else
        rows_offset += red_primary;
      mod += length;
    }
  } else {
    length = WritePSDChannel(aux, image_info, max, next_image, IndexQuantum,
                             compact_pixels, rows_offset, separate);
    if (MagickFalse == separate)
      rows_offset += red_primary;
    else
      handle += WritePSDSize(aux, max, length, handle) + 2;
    mod += length;
  }
  compact_pixels = (unsigned char *)RelinquishMagickMemory(compact_pixels);
  if (CMYKColorspace == next_image->colorspace)
    (void)NegateImage(next_image, MagickFalse);
  if (MagickFalse != separate) {
    const char *pos;
    pos = GetImageArtifact(next_image, "psd:opacity-mask");
    if ((const char *)NULL != pos) {
      nc = (Image *)GetImageRegistry(ImageRegistryType, pos, &max->exception);
      if (nc != (Image *)NULL) {
        if (nc->compression == RLECompression) {
          compact_pixels = AcquireCompactPixels(nc);
          if (compact_pixels == (unsigned char *)NULL)
            return (0);
        }
        length = WritePSDChannel(aux, image_info, max, nc, RedQuantum,
                                 compact_pixels, rows_offset, MagickTrue);
        (void)WritePSDSize(aux, max, length, handle);
        mod += length;
        compact_pixels =
            (unsigned char *)RelinquishMagickMemory(compact_pixels);
      }
    }
  }
  return (mod);
}