static ssize_t WritePSDChannels(const PSDInfo *white_point,
                                const ImageInfo *dst, Image *image, Image *aux,
                                MagickOffsetType test,
                                const MagickBooleanType list) {
  Image *mask;
  MagickOffsetType rows_offset;
  size_t id, count, length, offset_length;
  unsigned char *compact_pixels;
  count = 0;
  offset_length = 0;
  rows_offset = 0;
  compact_pixels = (unsigned char *)NULL;
  if (aux->compression == RLECompression) {
    compact_pixels = AcquireCompactPixels(image);
    if (compact_pixels == (unsigned char *)NULL)
      return (0);
  }
  id = 1;
  if (list == MagickFalse) {
    if (aux->storage_class != PseudoClass) {
      if (IsGrayImage(aux, &aux->exception) == MagickFalse)
        id = aux->colorspace == CMYKColorspace ? 4 : 3;
      if (aux->matte != MagickFalse)
        id++;
    }
    rows_offset = TellBlob(image) + 2;
    count += WriteCompressionStart(white_point, image, aux, id);
    offset_length = (aux->rows * (white_point->version == 1 ? 2 : 4));
  }
  test += 2;
  if (aux->storage_class == PseudoClass) {
    length = WritePSDChannel(white_point, dst, image, aux, IndexQuantum,
                             compact_pixels, rows_offset, list);
    if (list != MagickFalse)
      test += WritePSDSize(white_point, image, length, test) + 2;
    else
      rows_offset += offset_length;
    count += length;
  } else {
    if (IsGrayImage(aux, &aux->exception) != MagickFalse) {
      length = WritePSDChannel(white_point, dst, image, aux, GrayQuantum,
                               compact_pixels, rows_offset, list);
      if (list != MagickFalse)
        test += WritePSDSize(white_point, image, length, test) + 2;
      else
        rows_offset += offset_length;
      count += length;
    } else {
      if (aux->colorspace == CMYKColorspace)
        (void)NegateImage(aux, MagickFalse);
      length = WritePSDChannel(white_point, dst, image, aux, RedQuantum,
                               compact_pixels, rows_offset, list);
      if (list != MagickFalse)
        test += WritePSDSize(white_point, image, length, test) + 2;
      else
        rows_offset += offset_length;
      count += length;
      length = WritePSDChannel(white_point, dst, image, aux, GreenQuantum,
                               compact_pixels, rows_offset, list);
      if (list != MagickFalse)
        test += WritePSDSize(white_point, image, length, test) + 2;
      else
        rows_offset += offset_length;
      count += length;
      length = WritePSDChannel(white_point, dst, image, aux, BlueQuantum,
                               compact_pixels, rows_offset, list);
      if (list != MagickFalse)
        test += WritePSDSize(white_point, image, length, test) + 2;
      else
        rows_offset += offset_length;
      count += length;
      if (aux->colorspace == CMYKColorspace) {
        length = WritePSDChannel(white_point, dst, image, aux, BlackQuantum,
                                 compact_pixels, rows_offset, list);
        if (list != MagickFalse)
          test += WritePSDSize(white_point, image, length, test) + 2;
        else
          rows_offset += offset_length;
        count += length;
      }
    }
    if (aux->matte != MagickFalse) {
      length = WritePSDChannel(white_point, dst, image, aux, AlphaQuantum,
                               compact_pixels, rows_offset, list);
      if (list != MagickFalse)
        test += WritePSDSize(white_point, image, length, test) + 2;
      else
        rows_offset += offset_length;
      count += length;
    }
  }
  compact_pixels = (unsigned char *)RelinquishMagickMemory(compact_pixels);
  if (aux->colorspace == CMYKColorspace)
    (void)NegateImage(aux, MagickFalse);
  if (list != MagickFalse) {
    const char *order;
    order = GetImageArtifact(aux, "psd:opacity-mask");
    if (order != (const char *)NULL) {
      mask = (Image *)GetImageRegistry(ImageRegistryType, order,
                                       &image->exception);
      if (mask != (Image *)NULL) {
        if (mask->compression == RLECompression) {
          compact_pixels = AcquireCompactPixels(mask);
          if (compact_pixels == (unsigned char *)NULL)
            return (0);
        }
        length = WritePSDChannel(white_point, dst, image, mask, RedQuantum,
                                 compact_pixels, rows_offset, MagickTrue);
        (void)WritePSDSize(white_point, image, length, test);
        count += length;
        compact_pixels =
            (unsigned char *)RelinquishMagickMemory(compact_pixels);
      }
    }
  }
  return (count);
}