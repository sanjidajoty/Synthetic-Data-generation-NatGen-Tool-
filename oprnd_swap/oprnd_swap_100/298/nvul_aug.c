static Image *ReadPSDImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  Image *image;
  MagickBooleanType has_merged_image, skip_layers;
  MagickOffsetType offset;
  MagickSizeType length;
  MagickBooleanType status;
  PSDInfo psd_info;
  register ssize_t i;
  ssize_t count;
  unsigned char *data; /*
Open image file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  image = AcquireImage(image_info, exception);
  status = OpenBlob(image_info, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == status) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read image header.
*/
  image->endian = MSBEndian;
  count = ReadBlob(image, 4, (unsigned char *)psd_info.signature);
  psd_info.version = ReadBlobMSBShort(image);
  if ((0 == count) || (0 != LocaleNCompare(psd_info.signature, "8BPS", 4)) ||
      ((1 != psd_info.version) && (2 != psd_info.version)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ReadBlob(image, 6, psd_info.reserved);
  psd_info.channels = ReadBlobMSBShort(image);
  if (MaxPSDChannels < psd_info.channels)
    ThrowReaderException(CorruptImageError, "MaximumChannelsExceeded");
  psd_info.rows = ReadBlobMSBLong(image);
  psd_info.columns = ReadBlobMSBLong(image);
  if ((1 == psd_info.version) &&
      ((30000 < psd_info.rows) || (30000 < psd_info.columns)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  psd_info.depth = ReadBlobMSBShort(image);
  if ((1 != psd_info.depth) && (8 != psd_info.depth) && (16 != psd_info.depth))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  psd_info.mode = ReadBlobMSBShort(image);
  if (MagickFalse != image->debug)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(),
        "  Image is %.20g x %.20g with channels=%.20g, depth=%.20g, mode=%s",
        (double)psd_info.columns, (double)psd_info.rows,
        (double)psd_info.channels, (double)psd_info.depth,
        ModeToString((PSDImageType)psd_info.mode)); /*
Initialize image.
*/
  image->depth = psd_info.depth;
  image->columns = psd_info.columns;
  image->rows = psd_info.rows;
  status = SetImageExtent(image, image->columns, image->rows, exception);
  if (MagickFalse == status)
    return (DestroyImageList(image));
  if (MagickFalse == SetImageBackgroundColor(image, exception)) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  }
  if (LabMode == psd_info.mode)
    SetImageColorspace(image, LabColorspace, exception);
  if (CMYKMode == psd_info.mode) {
    SetImageColorspace(image, CMYKColorspace, exception);
    image->alpha_trait =
        4 < psd_info.channels ? BlendPixelTrait : UndefinedPixelTrait;
  } else if ((BitmapMode == psd_info.mode) ||
             (GrayscaleMode == psd_info.mode) ||
             (DuotoneMode == psd_info.mode)) {
    status = AcquireImageColormap(image, 16 != psd_info.depth ? 256 : 65536,
                                  exception);
    if (MagickFalse == status)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (MagickFalse != image->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Image colormap allocated");
    SetImageColorspace(image, GRAYColorspace, exception);
    image->alpha_trait =
        1 < psd_info.channels ? BlendPixelTrait : UndefinedPixelTrait;
  } else
    image->alpha_trait =
        3 < psd_info.channels ? BlendPixelTrait : UndefinedPixelTrait; /*
Read PSD raster colormap only present for indexed and duotone images.
*/
  length = ReadBlobMSBLong(image);
  if (0 != length) {
    if (MagickFalse != image->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  reading colormap");
    if (DuotoneMode == psd_info.mode) { /*
Duotone image data;  the format of this data is undocumented.
*/
      data =
          (unsigned char *)AcquireQuantumMemory((size_t)length, sizeof(*data));
      if ((unsigned char *)NULL == data)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(image, (size_t)length, data);
      data = (unsigned char *)RelinquishMagickMemory(data);
    } else {
      size_t number_colors; /*
Read PSD raster colormap.
*/
      number_colors = length / 3;
      if (65536 < number_colors)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      if (MagickFalse == AcquireImageColormap(image, number_colors, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (i = 0; (ssize_t)image->colors > i; i++)
        image->colormap[i].red =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
      for (i = 0; (ssize_t)image->colors > i; i++)
        image->colormap[i].green =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
      for (i = 0; (ssize_t)image->colors > i; i++)
        image->colormap[i].blue =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
      image->alpha_trait = UndefinedPixelTrait;
    }
  }
  if ((1 == image->depth) && (PseudoClass != image->storage_class))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  has_merged_image = MagickTrue;
  length = ReadBlobMSBLong(image);
  if (0 != length) {
    unsigned char *blocks; /*
Image resources block.
*/
    if (MagickFalse != image->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  reading image resource blocks - %.20g bytes",
                           (double)((MagickOffsetType)length));
    blocks =
        (unsigned char *)AcquireQuantumMemory((size_t)length, sizeof(*blocks));
    if ((unsigned char *)NULL == blocks)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    count = ReadBlob(image, (size_t)length, blocks);
    if (((ssize_t)length != count) ||
        (0 != LocaleNCompare((char *)blocks, "8BIM", 4))) {
      blocks = (unsigned char *)RelinquishMagickMemory(blocks);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    ParseImageResourceBlocks(image, blocks, (size_t)length, &has_merged_image,
                             exception);
    blocks = (unsigned char *)RelinquishMagickMemory(blocks);
  } /*
Layer and mask block.
*/
  length = GetPSDSize(&psd_info, image);
  if (8 == length) {
    length = ReadBlobMSBLong(image);
    length = ReadBlobMSBLong(image);
  }
  offset = TellBlob(image);
  skip_layers = MagickFalse;
  if ((1 == image_info->number_scenes) && (0 == image_info->scene) &&
      (MagickFalse != has_merged_image)) {
    if (MagickFalse != image->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  read composite only");
    skip_layers = MagickTrue;
  }
  if (0 == length) {
    if (MagickFalse != image->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  image has no layers");
  } else {
    if (MagickTrue !=
        ReadPSDLayers(image, image_info, &psd_info, skip_layers, exception)) {
      (void)CloseBlob(image);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    } /*
Skip the rest of the layer and mask information.
*/
    SeekBlob(image, offset + length, SEEK_SET);
  } /*
If we are only "pinging" the image, then we're done - so return.
*/
  if (MagickFalse != image_info->ping) {
    (void)CloseBlob(image);
    return (GetFirstImageInList(image));
  } /*
Read the precombined layer, present for PSD < 4 compatibility.
*/
  if (MagickFalse != image->debug)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  reading the precombined layer");
  if ((MagickFalse != has_merged_image) || (1 == GetImageListLength(image)))
    has_merged_image = (MagickBooleanType)ReadPSDMergedImage(
        image_info, image, &psd_info, exception);
  if ((MagickFalse == has_merged_image) && (1 == GetImageListLength(image)) &&
      (0 != length)) {
    SeekBlob(image, offset, SEEK_SET);
    status =
        ReadPSDLayers(image, image_info, &psd_info, MagickFalse, exception);
    if (MagickTrue != status) {
      (void)CloseBlob(image);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    }
  }
  if ((MagickFalse == has_merged_image) && (1 < GetImageListLength(image))) {
    Image *merged;
    SetImageAlphaChannel(image, TransparentAlphaChannel, exception);
    image->background_color.alpha = TransparentAlpha;
    image->background_color.alpha_trait = BlendPixelTrait;
    merged = MergeImageLayers(image, FlattenLayer, exception);
    ReplaceImageInList(&image, merged);
  }
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}