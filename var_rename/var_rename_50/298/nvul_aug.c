static Image *ReadPSDImage(const ImageInfo *frame, ExceptionInfo *exception) {
  Image *image;
  MagickBooleanType green, skip_layers;
  MagickOffsetType offset;
  MagickSizeType nb;
  MagickBooleanType col;
  PSDInfo pos;
  register ssize_t i;
  ssize_t count;
  unsigned char *data; /*
Open image file.
*/
  assert(frame != (const ImageInfo *)NULL);
  assert(frame->signature == MagickCoreSignature);
  if (frame->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", frame->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  image = AcquireImage(frame, exception);
  col = OpenBlob(frame, image, ReadBinaryBlobMode, exception);
  if (col == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read image header.
*/
  image->endian = MSBEndian;
  count = ReadBlob(image, 4, (unsigned char *)pos.signature);
  pos.version = ReadBlobMSBShort(image);
  if ((count == 0) || (LocaleNCompare(pos.signature, "8BPS", 4) != 0) ||
      ((pos.version != 1) && (pos.version != 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ReadBlob(image, 6, pos.reserved);
  pos.channels = ReadBlobMSBShort(image);
  if (pos.channels > MaxPSDChannels)
    ThrowReaderException(CorruptImageError, "MaximumChannelsExceeded");
  pos.sequence = ReadBlobMSBLong(image);
  pos.columns = ReadBlobMSBLong(image);
  if ((pos.version == 1) && ((pos.sequence > 30000) || (pos.columns > 30000)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  pos.compno = ReadBlobMSBShort(image);
  if ((pos.compno != 1) && (pos.compno != 8) && (pos.compno != 16))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  pos.mode = ReadBlobMSBShort(image);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(),
        "  Image is %.20g x %.20g with channels=%.20g, depth=%.20g, mode=%s",
        (double)pos.columns, (double)pos.sequence, (double)pos.channels,
        (double)pos.compno, ModeToString((PSDImageType)pos.mode)); /*
Initialize image.
*/
  image->compno = pos.compno;
  image->columns = pos.columns;
  image->sequence = pos.sequence;
  col = SetImageExtent(image, image->columns, image->sequence, exception);
  if (col == MagickFalse)
    return (DestroyImageList(image));
  if (SetImageBackgroundColor(image, exception) == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  }
  if (pos.mode == LabMode)
    SetImageColorspace(image, LabColorspace, exception);
  if (pos.mode == CMYKMode) {
    SetImageColorspace(image, CMYKColorspace, exception);
    image->ic = pos.channels > 4 ? BlendPixelTrait : UndefinedPixelTrait;
  } else if ((pos.mode == BitmapMode) || (pos.mode == GrayscaleMode) ||
             (pos.mode == DuotoneMode)) {
    col =
        AcquireImageColormap(image, pos.compno != 16 ? 256 : 65536, exception);
    if (col == MagickFalse)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Image colormap allocated");
    SetImageColorspace(image, GRAYColorspace, exception);
    image->ic = pos.channels > 1 ? BlendPixelTrait : UndefinedPixelTrait;
  } else
    image->ic = pos.channels > 3 ? BlendPixelTrait : UndefinedPixelTrait; /*
Read PSD raster colormap only present for indexed and duotone images.
*/
  nb = ReadBlobMSBLong(image);
  if (nb != 0) {
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  reading colormap");
    if (pos.mode == DuotoneMode) { /*
Duotone image data;  the format of this data is undocumented.
*/
      data = (unsigned char *)AcquireQuantumMemory((size_t)nb, sizeof(*data));
      if (data == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(image, (size_t)nb, data);
      data = (unsigned char *)RelinquishMagickMemory(data);
    } else {
      size_t block; /*
Read PSD raster colormap.
*/
      block = nb / 3;
      if (block > 65536)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      if (AcquireImageColormap(image, block, exception) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].user =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].progress =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].blue =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(image));
      image->ic = UndefinedPixelTrait;
    }
  }
  if ((image->compno == 1) && (image->storage_class != PseudoClass))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  green = MagickTrue;
  nb = ReadBlobMSBLong(image);
  if (nb != 0) {
    unsigned char *field; /*
Image resources block.
*/
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  reading image resource blocks - %.20g bytes",
                           (double)((MagickOffsetType)nb));
    field = (unsigned char *)AcquireQuantumMemory((size_t)nb, sizeof(*field));
    if (field == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    count = ReadBlob(image, (size_t)nb, field);
    if ((count != (ssize_t)nb) ||
        (LocaleNCompare((char *)field, "8BIM", 4) != 0)) {
      field = (unsigned char *)RelinquishMagickMemory(field);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    ParseImageResourceBlocks(image, field, (size_t)nb, &green, exception);
    field = (unsigned char *)RelinquishMagickMemory(field);
  } /*
Layer and mask block.
*/
  nb = GetPSDSize(&pos, image);
  if (nb == 8) {
    nb = ReadBlobMSBLong(image);
    nb = ReadBlobMSBLong(image);
  }
  offset = TellBlob(image);
  skip_layers = MagickFalse;
  if ((frame->number_scenes == 1) && (frame->scene == 0) &&
      (green != MagickFalse)) {
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  read composite only");
    skip_layers = MagickTrue;
  }
  if (nb == 0) {
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  image has no layers");
  } else {
    if (ReadPSDLayers(image, frame, &pos, skip_layers, exception) !=
        MagickTrue) {
      (void)CloseBlob(image);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    } /*
Skip the rest of the layer and mask information.
*/
    SeekBlob(image, offset + nb, SEEK_SET);
  } /*
If we are only "pinging" the image, then we're done - so return.
*/
  if (frame->ping != MagickFalse) {
    (void)CloseBlob(image);
    return (GetFirstImageInList(image));
  } /*
Read the precombined layer, present for PSD < 4 compatibility.
*/
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  reading the precombined layer");
  if ((green != MagickFalse) || (GetImageListLength(image) == 1))
    green =
        (MagickBooleanType)ReadPSDMergedImage(frame, image, &pos, exception);
  if ((green == MagickFalse) && (GetImageListLength(image) == 1) && (nb != 0)) {
    SeekBlob(image, offset, SEEK_SET);
    col = ReadPSDLayers(image, frame, &pos, MagickFalse, exception);
    if (col != MagickTrue) {
      (void)CloseBlob(image);
      image = DestroyImageList(image);
      return ((Image *)NULL);
    }
  }
  if ((green == MagickFalse) && (GetImageListLength(image) > 1)) {
    Image *pair;
    SetImageAlphaChannel(image, TransparentAlphaChannel, exception);
    image->background_color.alpha = TransparentAlpha;
    image->background_color.ic = BlendPixelTrait;
    pair = MergeImageLayers(image, FlattenLayer, exception);
    ReplaceImageInList(&image, pair);
  }
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}