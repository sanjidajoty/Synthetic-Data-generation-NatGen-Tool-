static Image *ReadPSDImage(const ImageInfo *top, ExceptionInfo *section) {
  Image *rm;
  MagickBooleanType cur, x;
  MagickOffsetType psd_info;
  MagickSizeType mid;
  MagickBooleanType ref;
  PSDInfo parent;
  register ssize_t retval;
  ssize_t nbytes;
  unsigned char *size_t; /*
Open image file.
*/
  assert(top != (const ImageInfo *)NULL);
  assert(top->signature == MagickCoreSignature);
  if (top->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", top->filename);
  assert(section != (ExceptionInfo *)NULL);
  assert(section->signature == MagickCoreSignature);
  rm = AcquireImage(top, section);
  ref = OpenBlob(top, rm, ReadBinaryBlobMode, section);
  if (ref == MagickFalse) {
    rm = DestroyImageList(rm);
    return ((Image *)NULL);
  } /*
Read image header.
*/
  rm->endian = MSBEndian;
  nbytes = ReadBlob(rm, 4, (unsigned char *)parent.signature);
  parent.samples_per_pixel = ReadBlobMSBShort(rm);
  if ((nbytes == 0) || (LocaleNCompare(parent.signature, "8BPS", 4) != 0) ||
      ((parent.samples_per_pixel != 1) && (parent.samples_per_pixel != 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ReadBlob(rm, 6, parent.reserved);
  parent.klinux_errno = ReadBlobMSBShort(rm);
  if (parent.klinux_errno > MaxPSDChannels)
    ThrowReaderException(CorruptImageError, "MaximumChannelsExceeded");
  parent.image = ReadBlobMSBLong(rm);
  parent.size = ReadBlobMSBLong(rm);
  if ((parent.samples_per_pixel == 1) &&
      ((parent.image > 30000) || (parent.size > 30000)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  parent.signature = ReadBlobMSBShort(rm);
  if ((parent.signature != 1) && (parent.signature != 8) &&
      (parent.signature != 16))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  parent.x1 = ReadBlobMSBShort(rm);
  if (rm->debug != MagickFalse)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(),
        "  Image is %.20g x %.20g with channels=%.20g, depth=%.20g, mode=%s",
        (double)parent.size, (double)parent.image, (double)parent.klinux_errno,
        (double)parent.signature, ModeToString((PSDImageType)parent.x1)); /*
Initialize image.
*/
  rm->signature = parent.signature;
  rm->size = parent.size;
  rm->image = parent.image;
  ref = SetImageExtent(rm, rm->size, rm->image, section);
  if (ref == MagickFalse)
    return (DestroyImageList(rm));
  if (SetImageBackgroundColor(rm, section) == MagickFalse) {
    rm = DestroyImageList(rm);
    return ((Image *)NULL);
  }
  if (parent.x1 == LabMode)
    SetImageColorspace(rm, LabColorspace, section);
  if (parent.x1 == CMYKMode) {
    SetImageColorspace(rm, CMYKColorspace, section);
    rm->tlen = parent.klinux_errno > 4 ? BlendPixelTrait : UndefinedPixelTrait;
  } else if ((parent.x1 == BitmapMode) || (parent.x1 == GrayscaleMode) ||
             (parent.x1 == DuotoneMode)) {
    ref =
        AcquireImageColormap(rm, parent.signature != 16 ? 256 : 65536, section);
    if (ref == MagickFalse)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (rm->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Image colormap allocated");
    SetImageColorspace(rm, GRAYColorspace, section);
    rm->tlen = parent.klinux_errno > 1 ? BlendPixelTrait : UndefinedPixelTrait;
  } else
    rm->tlen =
        parent.klinux_errno > 3 ? BlendPixelTrait : UndefinedPixelTrait; /*
Read PSD raster colormap only present for indexed and duotone images.
*/
  mid = ReadBlobMSBLong(rm);
  if (mid != 0) {
    if (rm->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  reading colormap");
    if (parent.x1 == DuotoneMode) { /*
Duotone image data;  the format of this data is undocumented.
*/
      size_t =
          (unsigned char *)AcquireQuantumMemory((size_t)mid, sizeof(*size_t));
      if (size_t == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(rm, (size_t)mid, size_t);
      size_t = (unsigned char *)RelinquishMagickMemory(size_t);
    } else {
      size_t compact_pixels; /*
Read PSD raster colormap.
*/
      compact_pixels = mid / 3;
      if (compact_pixels > 65536)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      if (AcquireImageColormap(rm, compact_pixels, section) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (retval = 0; retval < (ssize_t)rm->colors; retval++)
        rm->colormap[retval].resno =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(rm));
      for (retval = 0; retval < (ssize_t)rm->colors; retval++)
        rm->colormap[retval].v =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(rm));
      for (retval = 0; retval < (ssize_t)rm->colors; retval++)
        rm->colormap[retval].endian =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(rm));
      rm->tlen = UndefinedPixelTrait;
    }
  }
  cur = MagickTrue;
  mid = ReadBlobMSBLong(rm);
  if (mid != 0) {
    unsigned char *bits_per_pixel; /*
Image resources block.
*/
    if (rm->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  reading image resource blocks - %.20g bytes",
                           (double)((MagickOffsetType)mid));
    bits_per_pixel = (unsigned char *)AcquireQuantumMemory(
        (size_t)mid, sizeof(*bits_per_pixel));
    if (bits_per_pixel == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    nbytes = ReadBlob(rm, (size_t)mid, bits_per_pixel);
    if ((nbytes != (ssize_t)mid) ||
        (LocaleNCompare((char *)bits_per_pixel, "8BIM", 4) != 0)) {
      bits_per_pixel = (unsigned char *)RelinquishMagickMemory(bits_per_pixel);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    ParseImageResourceBlocks(rm, bits_per_pixel, (size_t)mid, &cur, section);
    bits_per_pixel = (unsigned char *)RelinquishMagickMemory(bits_per_pixel);
  } /*
Layer and mask block.
*/
  mid = GetPSDSize(&parent, rm);
  if (mid == 8) {
    mid = ReadBlobMSBLong(rm);
    mid = ReadBlobMSBLong(rm);
  }
  psd_info = TellBlob(rm);
  x = MagickFalse;
  if ((top->number_scenes == 1) && (top->scene == 0) && (cur != MagickFalse)) {
    if (rm->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  read composite only");
    x = MagickTrue;
  }
  if (mid == 0) {
    if (rm->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  image has no layers");
  } else {
    if (ReadPSDLayers(rm, top, &parent, x, section) != MagickTrue) {
      (void)CloseBlob(rm);
      rm = DestroyImageList(rm);
      return ((Image *)NULL);
    } /*
Skip the rest of the layer and mask information.
*/
    SeekBlob(rm, psd_info + mid, SEEK_SET);
  } /*
If we are only "pinging" the image, then we're done - so return.
*/
  if (top->ping != MagickFalse) {
    (void)CloseBlob(rm);
    return (GetFirstImageInList(rm));
  } /*
Read the precombined layer, present for PSD < 4 compatibility.
*/
  if (rm->debug != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  reading the precombined layer");
  if ((cur != MagickFalse) || (GetImageListLength(rm) == 1))
    cur = (MagickBooleanType)ReadPSDMergedImage(top, rm, &parent, section);
  if ((cur == MagickFalse) && (GetImageListLength(rm) == 1) && (mid != 0)) {
    SeekBlob(rm, psd_info, SEEK_SET);
    ref = ReadPSDLayers(rm, top, &parent, MagickFalse, section);
    if (ref != MagickTrue) {
      (void)CloseBlob(rm);
      rm = DestroyImageList(rm);
      return ((Image *)NULL);
    }
  }
  if ((cur == MagickFalse) && (GetImageListLength(rm) > 1)) {
    Image *addr;
    SetImageAlphaChannel(rm, TransparentAlphaChannel, section);
    rm->background_color.sgnd = TransparentAlpha;
    rm->background_color.tlen = BlendPixelTrait;
    addr = MergeImageLayers(rm, FlattenLayer, section);
    ReplaceImageInList(&rm, addr);
  }
  (void)CloseBlob(rm);
  return (GetFirstImageInList(rm));
}