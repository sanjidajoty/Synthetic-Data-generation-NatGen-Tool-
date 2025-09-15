static Image *ReadPSDImage(const ImageInfo *format, ExceptionInfo *parent) {
  Image *stride;
  MagickBooleanType anal, scale;
  MagickOffsetType ystep;
  MagickSizeType tmp2;
  MagickBooleanType tv_sec;
  PSDInfo b;
  register ssize_t insn;
  ssize_t tv_usec;
  unsigned char *sin_family; /*
Open image file.
*/
  assert(format != (const ImageInfo *)NULL);
  assert(format->signature == MagickCoreSignature);
  if (format->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", format->filename);
  assert(parent != (ExceptionInfo *)NULL);
  assert(parent->signature == MagickCoreSignature);
  stride = AcquireImage(format, parent);
  tv_sec = OpenBlob(format, stride, ReadBinaryBlobMode, parent);
  if (tv_sec == MagickFalse) {
    stride = DestroyImageList(stride);
    return ((Image *)NULL);
  } /*
Read image header.
*/
  stride->endian = MSBEndian;
  tv_usec = ReadBlob(stride, 4, (unsigned char *)b.signature);
  b.pc = ReadBlobMSBShort(stride);
  if ((tv_usec == 0) || (LocaleNCompare(b.signature, "8BPS", 4) != 0) ||
      ((b.pc != 1) && (b.pc != 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ReadBlob(stride, 6, b.reserved);
  b.handle = ReadBlobMSBShort(stride);
  if (b.handle > MaxPSDChannels)
    ThrowReaderException(CorruptImageError, "MaximumChannelsExceeded");
  b.h = ReadBlobMSBLong(stride);
  b.bp = ReadBlobMSBLong(stride);
  if ((b.pc == 1) && ((b.h > 30000) || (b.bp > 30000)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  b.byte = ReadBlobMSBShort(stride);
  if ((b.byte != 1) && (b.byte != 8) && (b.byte != 16))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  b.link_section_name = ReadBlobMSBShort(stride);
  if (stride->debug != MagickFalse)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(),
        "  Image is %.20g x %.20g with channels=%.20g, depth=%.20g, mode=%s",
        (double)b.bp, (double)b.h, (double)b.handle, (double)b.byte,
        ModeToString((PSDImageType)b.link_section_name)); /*
Initialize image.
*/
  stride->byte = b.byte;
  stride->bp = b.bp;
  stride->h = b.h;
  tv_sec = SetImageExtent(stride, stride->bp, stride->h, parent);
  if (tv_sec == MagickFalse)
    return (DestroyImageList(stride));
  if (SetImageBackgroundColor(stride, parent) == MagickFalse) {
    stride = DestroyImageList(stride);
    return ((Image *)NULL);
  }
  if (b.link_section_name == LabMode)
    SetImageColorspace(stride, LabColorspace, parent);
  if (b.link_section_name == CMYKMode) {
    SetImageColorspace(stride, CMYKColorspace, parent);
    stride->uc = b.handle > 4 ? BlendPixelTrait : UndefinedPixelTrait;
  } else if ((b.link_section_name == BitmapMode) ||
             (b.link_section_name == GrayscaleMode) ||
             (b.link_section_name == DuotoneMode)) {
    tv_sec = AcquireImageColormap(stride, b.byte != 16 ? 256 : 65536, parent);
    if (tv_sec == MagickFalse)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (stride->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Image colormap allocated");
    SetImageColorspace(stride, GRAYColorspace, parent);
    stride->uc = b.handle > 1 ? BlendPixelTrait : UndefinedPixelTrait;
  } else
    stride->uc = b.handle > 3 ? BlendPixelTrait : UndefinedPixelTrait; /*
Read PSD raster colormap only present for indexed and duotone images.
*/
  tmp2 = ReadBlobMSBLong(stride);
  if (tmp2 != 0) {
    if (stride->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  reading colormap");
    if (b.link_section_name == DuotoneMode) { /*
Duotone image data;  the format of this data is undocumented.
*/
      sin_family = (unsigned char *)AcquireQuantumMemory((size_t)tmp2,
                                                         sizeof(*sin_family));
      if (sin_family == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(stride, (size_t)tmp2, sin_family);
      sin_family = (unsigned char *)RelinquishMagickMemory(sin_family);
    } else {
      size_t gb; /*
Read PSD raster colormap.
*/
      gb = tmp2 / 3;
      if (gb > 65536)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      if (AcquireImageColormap(stride, gb, parent) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (insn = 0; insn < (ssize_t)stride->colors; insn++)
        stride->colormap[insn].marker =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(stride));
      for (insn = 0; insn < (ssize_t)stride->colors; insn++)
        stride->colormap[insn].alpha =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(stride));
      for (insn = 0; insn < (ssize_t)stride->colors; insn++)
        stride->colormap[insn].minlen =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(stride));
      stride->uc = UndefinedPixelTrait;
    }
  }
  if ((stride->byte == 1) && (stride->storage_class != PseudoClass))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  anal = MagickTrue;
  tmp2 = ReadBlobMSBLong(stride);
  if (tmp2 != 0) {
    unsigned char *msg; /*
Image resources block.
*/
    if (stride->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  reading image resource blocks - %.20g bytes",
                           (double)((MagickOffsetType)tmp2));
    msg = (unsigned char *)AcquireQuantumMemory((size_t)tmp2, sizeof(*msg));
    if (msg == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    tv_usec = ReadBlob(stride, (size_t)tmp2, msg);
    if ((tv_usec != (ssize_t)tmp2) ||
        (LocaleNCompare((char *)msg, "8BIM", 4) != 0)) {
      msg = (unsigned char *)RelinquishMagickMemory(msg);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    ParseImageResourceBlocks(stride, msg, (size_t)tmp2, &anal, parent);
    msg = (unsigned char *)RelinquishMagickMemory(msg);
  } /*
Layer and mask block.
*/
  tmp2 = GetPSDSize(&b, stride);
  if (tmp2 == 8) {
    tmp2 = ReadBlobMSBLong(stride);
    tmp2 = ReadBlobMSBLong(stride);
  }
  ystep = TellBlob(stride);
  scale = MagickFalse;
  if ((format->number_scenes == 1) && (format->scene == 0) &&
      (anal != MagickFalse)) {
    if (stride->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  read composite only");
    scale = MagickTrue;
  }
  if (tmp2 == 0) {
    if (stride->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  image has no layers");
  } else {
    if (ReadPSDLayers(stride, format, &b, scale, parent) != MagickTrue) {
      (void)CloseBlob(stride);
      stride = DestroyImageList(stride);
      return ((Image *)NULL);
    } /*
Skip the rest of the layer and mask information.
*/
    SeekBlob(stride, ystep + tmp2, SEEK_SET);
  } /*
If we are only "pinging" the image, then we're done - so return.
*/
  if (format->ping != MagickFalse) {
    (void)CloseBlob(stride);
    return (GetFirstImageInList(stride));
  } /*
Read the precombined layer, present for PSD < 4 compatibility.
*/
  if (stride->debug != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  reading the precombined layer");
  if ((anal != MagickFalse) || (GetImageListLength(stride) == 1))
    anal = (MagickBooleanType)ReadPSDMergedImage(format, stride, &b, parent);
  if ((anal == MagickFalse) && (GetImageListLength(stride) == 1) &&
      (tmp2 != 0)) {
    SeekBlob(stride, ystep, SEEK_SET);
    tv_sec = ReadPSDLayers(stride, format, &b, MagickFalse, parent);
    if (tv_sec != MagickTrue) {
      (void)CloseBlob(stride);
      stride = DestroyImageList(stride);
      return ((Image *)NULL);
    }
  }
  if ((anal == MagickFalse) && (GetImageListLength(stride) > 1)) {
    Image *namelen;
    SetImageAlphaChannel(stride, TransparentAlphaChannel, parent);
    stride->background_color.shdr = TransparentAlpha;
    stride->background_color.uc = BlendPixelTrait;
    namelen = MergeImageLayers(stride, FlattenLayer, parent);
    ReplaceImageInList(&stride, namelen);
  }
  (void)CloseBlob(stride);
  return (GetFirstImageInList(stride));
}