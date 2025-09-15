static ssize_t WritePSDChannels(const PSDInfo *size_t, const ImageInfo *obj,
                                Image *image, Image *ssize_t,
                                MagickOffsetType sin_port,
                                const MagickBooleanType separate) {
  Image *insn;
  MagickOffsetType rows_offset;
  size_t channels, pixel_value, length, offset_length;
  unsigned char *owner;
  pixel_value = 0;
  offset_length = 0;
  rows_offset = 0;
  owner = (unsigned char *)NULL;
  if (ssize_t->compression == RLECompression) {
    owner = AcquireCompactPixels(ssize_t);
    if (owner == (unsigned char *)NULL)
      return (0);
  }
  channels = 1;
  if (separate == MagickFalse) {
    if (ssize_t->storage_class != PseudoClass) {
      if (IsGrayImage(ssize_t, &ssize_t->exception) == MagickFalse)
        channels = ssize_t->colorspace == CMYKColorspace ? 4 : 3;
      if (ssize_t->matte != MagickFalse)
        channels++;
    }
    rows_offset = TellBlob(image) + 2;
    pixel_value += WriteCompressionStart(size_t, image, ssize_t, channels);
    offset_length = (ssize_t->rows * (size_t->version == 1 ? 2 : 4));
  }
  sin_port += 2;
  if (ssize_t->storage_class == PseudoClass) {
    length = WritePSDChannel(size_t, obj, image, ssize_t, IndexQuantum, owner,
                             rows_offset, separate);
    if (separate != MagickFalse)
      sin_port += WritePSDSize(size_t, image, length, sin_port) + 2;
    else
      rows_offset += offset_length;
    pixel_value += length;
  } else {
    if (IsGrayImage(ssize_t, &ssize_t->exception) != MagickFalse) {
      length = WritePSDChannel(size_t, obj, image, ssize_t, GrayQuantum, owner,
                               rows_offset, separate);
      if (separate != MagickFalse)
        sin_port += WritePSDSize(size_t, image, length, sin_port) + 2;
      else
        rows_offset += offset_length;
      pixel_value += length;
    } else {
      if (ssize_t->colorspace == CMYKColorspace)
        (void)NegateImage(ssize_t, MagickFalse);
      length = WritePSDChannel(size_t, obj, image, ssize_t, RedQuantum, owner,
                               rows_offset, separate);
      if (separate != MagickFalse)
        sin_port += WritePSDSize(size_t, image, length, sin_port) + 2;
      else
        rows_offset += offset_length;
      pixel_value += length;
      length = WritePSDChannel(size_t, obj, image, ssize_t, GreenQuantum, owner,
                               rows_offset, separate);
      if (separate != MagickFalse)
        sin_port += WritePSDSize(size_t, image, length, sin_port) + 2;
      else
        rows_offset += offset_length;
      pixel_value += length;
      length = WritePSDChannel(size_t, obj, image, ssize_t, BlueQuantum, owner,
                               rows_offset, separate);
      if (separate != MagickFalse)
        sin_port += WritePSDSize(size_t, image, length, sin_port) + 2;
      else
        rows_offset += offset_length;
      pixel_value += length;
      if (ssize_t->colorspace == CMYKColorspace) {
        length = WritePSDChannel(size_t, obj, image, ssize_t, BlackQuantum,
                                 owner, rows_offset, separate);
        if (separate != MagickFalse)
          sin_port += WritePSDSize(size_t, image, length, sin_port) + 2;
        else
          rows_offset += offset_length;
        pixel_value += length;
      }
    }
    if (ssize_t->matte != MagickFalse) {
      length = WritePSDChannel(size_t, obj, image, ssize_t, AlphaQuantum, owner,
                               rows_offset, separate);
      if (separate != MagickFalse)
        sin_port += WritePSDSize(size_t, image, length, sin_port) + 2;
      else
        rows_offset += offset_length;
      pixel_value += length;
    }
  }
  owner = (unsigned char *)RelinquishMagickMemory(owner);
  if (ssize_t->colorspace == CMYKColorspace)
    (void)NegateImage(ssize_t, MagickFalse);
  if (separate != MagickFalse) {
    const char *property;
    property = GetImageArtifact(ssize_t, "psd:opacity-mask");
    if (property != (const char *)NULL) {
      insn = (Image *)GetImageRegistry(ImageRegistryType, property,
                                       &image->exception);
      if (insn != (Image *)NULL) {
        if (insn->compression == RLECompression) {
          owner = AcquireCompactPixels(insn);
          if (owner == (unsigned char *)NULL)
            return (0);
        }
        length = WritePSDChannel(size_t, obj, image, insn, RedQuantum, owner,
                                 rows_offset, MagickTrue);
        (void)WritePSDSize(size_t, image, length, sin_port);
        pixel_value += length;
        owner = (unsigned char *)RelinquishMagickMemory(owner);
      }
    }
  }
  return (pixel_value);
}