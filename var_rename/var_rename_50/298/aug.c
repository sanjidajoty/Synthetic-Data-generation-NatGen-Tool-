static Image *ReadPSDImage(const ImageInfo *image_info, ExceptionInfo *type) {
  Image *image;
  MagickBooleanType client, std;
  MagickOffsetType offset;
  MagickSizeType max;
  MagickBooleanType rq_nvec;
  PSDInfo class_name;
  register ssize_t i;
  ssize_t count;
  unsigned char *rbin; /*
Open image file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  if (image_info->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert(type != (ExceptionInfo *)NULL);
  assert(type->signature == MagickCoreSignature);
  image = AcquireImage(image_info, type);
  rq_nvec = OpenBlob(image_info, image, ReadBinaryBlobMode, type);
  if (rq_nvec == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read image header.
*/
  image->endian = MSBEndian;
  count = ReadBlob(image, 4, (unsigned char *)class_name.signature);
  class_name.pirlvl = ReadBlobMSBShort(image);
  if ((count == 0) || (LocaleNCompare(class_name.signature, "8BPS", 4) != 0) ||
      ((class_name.pirlvl != 1) && (class_name.pirlvl != 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ReadBlob(image, 6, class_name.reserved);
  class_name.channels = ReadBlobMSBShort(image);
  if (class_name.channels > MaxPSDChannels)
    ThrowReaderException(CorruptImageError, "MaximumChannelsExceeded");
  class_name.anal = ReadBlobMSBLong(image);
  class_name.columns = ReadBlobMSBLong(image);
  if ((class_name.pirlvl == 1) &&
      ((class_name.anal > 30000) || (class_name.columns > 30000)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  class_name.depth = ReadBlobMSBShort(image);
  if ((class_name.depth != 1) && (class_name.depth != 8) &&
      (class_name.depth != 16))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  class_name.mode = ReadBlobMSBShort(image);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(),
        "  Image is %.20g x %.20g with channels=%.20g, depth=%.20g, mode=%s",
        (double)class_name.columns, (double)class_name.anal,
        (double)class_name.channels, (double)class_name.depth,
        ModeToString((PSDImageType)class_name.mode)); /*
Initialize image.
*/
  image->depth = class_name.depth;
  image->columns = class_name.columns;
  image->anal = class_name.anal;
  rq_nvec = SetImageExtent(image, image->columns, image->anal, type);
  if (rq_nvec == MagickFalse)
    return (DestroyImageList(image));
  if (SetImageBackgroundColor(image, type) == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  }
  if (class_name.mode == LabMode)
    SetImageColorspace(image, LabColorspace, type);
  if (class_name.mode == CMYKMode) {
    SetImageColorspace(image, CMYKColorspace, type);
    image->alpha_trait =
        class_name.channels > 4 ? BlendPixelTrait : UndefinedPixelTrait;
  } else if ((class_name.mode == BitmapMode) ||
             (class_name.mode == GrayscaleMode) ||
             (class_name.mode == DuotoneMode)) {
    rq_nvec =
        AcquireImageColormap(image, class_name.depth != 16 ? 256 : 65536, type);
    if (rq_nvec == MagickFalse)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Image colormap allocated");
    SetImageColorspace(image, GRAYColorspace, type);
    image->alpha_trait =
        class_name.channels > 1 ? BlendPixelTrait : UndefinedPixelTrait;
  } else
    image->alpha_trait =
        class_name.channels > 3 ? BlendPixelTrait : UndefinedPixelTrait; /*
Read PSD raster colormap only present for indexed and duotone images.
*/
  max = ReadBlobMSBLong(image);
  if (max != 0) {
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  reading colormap");
    if (class_name.mode == DuotoneMode) { /*
Duotone image data;  the format of this data is undocumented.
*/
      rbin = (unsigned char *)AcquireQuantumMemory((size_t)max, sizeof(*rbin));
      if (rbin == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(image, (size_t)max, rbin);
      rbin = (unsigned char *)RelinquishMagickMemory(rbin);
    } else {
      size_t number_colors; /*
Read PSD raster colormap.
*/
      number_colors = max / 3;
      if (number_colors > 65536)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      if (AcquireImageColormap(image, number_colors, type) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].cp =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].green =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].bits =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
      image->alpha_trait = UndefinedPixelTrait;
    }
  }
  client = MagickTrue;
  max = ReadBlobMSBLong(image);
  if (max != 0) {
    unsigned char *blocks; /*
Image resources block.
*/
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  reading image resource blocks - %.20g bytes",
                           (double)((MagickOffsetType)max));
    blocks =
        (unsigned char *)AcquireQuantumMemory((size_t)max, sizeof(*blocks));
    if (blocks == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    count = ReadBlob(image, (size_t)max, blocks);
    if ((count != (ssize_t)max) ||
        (LocaleNCompare((char *)blocks, "8BIM", 4) != 0)) {
      blocks = (unsigned char *)RelinquishMagickMemory(blocks);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    ParseImageResourceBlocks(image, blocks, (size_t)max, &client, type);
    blocks = (unsigned char *)RelinquishMagickMemory(blocks);
  } /*
Layer and mask block.
*/
  max = GetPSDSize(&class_name, image);
  if (max == 8) {
    max = ReadBlobMSBLong(image);
    max = ReadBlobMSBLong(image);
  }
  offset = TellBlob(image);
  std = MagickFalse;
  if ((image_info->number_scenes == 1) && (image_info->scene == 0) &&
      (client != MagickFalse)) {
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  read composite only");
    std = MagickTrue;
  }
  if (max == 0) {
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  image has no layers");
  } else {
    if (ReadPSDLayers(image, image_info, &class_name, std, type) !=
        MagickTrue) {
      (void)CloseBlob(image);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    } /*
Skip the rest of the layer and mask information.
*/
    SeekBlob(image, offset + max, SEEK_SET);
  } /*
If we are only "pinging" the image, then we're done - so return.
*/
  if (image_info->ping != MagickFalse) {
    (void)CloseBlob(image);
    return (GetFirstImageInList(image));
  } /*
Read the precombined layer, present for PSD < 4 compatibility.
*/
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  reading the precombined layer");
  if ((client != MagickFalse) || (GetImageListLength(image) == 1))
    client = (MagickBooleanType)ReadPSDMergedImage(image_info, image,
                                                   &class_name, type);
  if ((client == MagickFalse) && (GetImageListLength(image) == 1) &&
      (max != 0)) {
    SeekBlob(image, offset, SEEK_SET);
    rq_nvec = ReadPSDLayers(image, image_info, &class_name, MagickFalse, type);
    if (rq_nvec != MagickTrue) {
      (void)CloseBlob(image);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    }
  }
  if ((client == MagickFalse) && (GetImageListLength(image) > 1)) {
    Image *text;
    SetImageAlphaChannel(image, TransparentAlphaChannel, type);
    image->background_color.bp = TransparentAlpha;
    image->background_color.alpha_trait = BlendPixelTrait;
    text = MergeImageLayers(image, FlattenLayer, type);
    ReplaceImageInList(&image, text);
  }
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}