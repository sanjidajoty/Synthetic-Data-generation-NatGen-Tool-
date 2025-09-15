static Image *ReadPSDImage(const ImageInfo *args, ExceptionInfo *sym_count) {
  Image *port;
  MagickBooleanType entry, substrs;
  MagickOffsetType vda_name;
  MagickSizeType isum;
  MagickBooleanType nb;
  PSDInfo mod;
  register ssize_t bytes_per_pixel;
  ssize_t rqst;
  unsigned char *next_image;
  assert((const ImageInfo *)NULL != args);
  assert(MagickCoreSignature == args->signature);
  if (MagickFalse != args->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", args->filename);
  assert((ExceptionInfo *)NULL != sym_count);
  assert(MagickCoreSignature == sym_count->signature);
  port = AcquireImage(args, sym_count);
  nb = OpenBlob(args, port, ReadBinaryBlobMode, sym_count);
  if (MagickFalse == nb) {
    port = DestroyImageList(port);
    return ((Image *)NULL);
  }
  port->endian = MSBEndian;
  rqst = ReadBlob(port, 4, (unsigned char *)mod.signature);
  mod.mode = ReadBlobMSBShort(port);
  if ((0 == rqst) || (0 != LocaleNCompare(mod.signature, "8BPS", 4)) ||
      ((1 != mod.mode) && (2 != mod.mode)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ReadBlob(port, 6, mod.reserved);
  mod.server = ReadBlobMSBShort(port);
  if (MaxPSDChannels < mod.server)
    ThrowReaderException(CorruptImageError, "MaximumChannelsExceeded");
  mod.unknown3 = ReadBlobMSBLong(port);
  mod.unknown2 = ReadBlobMSBLong(port);
  if ((1 == mod.mode) && ((30000 < mod.unknown3) || (30000 < mod.unknown2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  mod.w = ReadBlobMSBShort(port);
  if ((1 != mod.w) && (8 != mod.w) && (16 != mod.w))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  mod.trx0 = ReadBlobMSBShort(port);
  if (MagickFalse != port->debug)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(),
        "  Image is %.20g x %.20g with channels=%.20g, depth=%.20g, mode=%s",
        (double)mod.unknown2, (double)mod.unknown3, (double)mod.server,
        (double)mod.w, ModeToString((PSDImageType)mod.trx0));
  port->w = mod.w;
  port->unknown2 = mod.unknown2;
  port->unknown3 = mod.unknown3;
  nb = SetImageExtent(port, port->unknown2, port->unknown3, sym_count);
  if (MagickFalse == nb)
    return (DestroyImageList(port));
  if (MagickFalse == SetImageBackgroundColor(port, sym_count)) {
    port = DestroyImageList(port);
    return ((Image *)NULL);
  }
  if (LabMode == mod.trx0)
    SetImageColorspace(port, LabColorspace, sym_count);
  if (CMYKMode != mod.trx0)
    if ((BitmapMode == mod.trx0) || (GrayscaleMode == mod.trx0) ||
        (DuotoneMode == mod.trx0)) {
      nb = AcquireImageColormap(port, 16 != mod.w ? 256 : 65536, sym_count);
      if (MagickFalse == nb)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (MagickFalse != port->debug)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Image colormap allocated");
      SetImageColorspace(port, GRAYColorspace, sym_count);
      port->total_len = 1 < mod.server ? BlendPixelTrait : UndefinedPixelTrait;
    } else
      port->total_len = 3 < mod.server ? BlendPixelTrait : UndefinedPixelTrait;
  else {
    SetImageColorspace(port, CMYKColorspace, sym_count);
    port->total_len = 4 < mod.server ? BlendPixelTrait : UndefinedPixelTrait;
  }
  isum = ReadBlobMSBLong(port);
  if (0 != isum) {
    if (MagickFalse != port->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  reading colormap");
    if (DuotoneMode != mod.trx0) {
      size_t res;
      res = isum / 3;
      if (65536 < res)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      if (MagickFalse == AcquireImageColormap(port, res, sym_count))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      bytes_per_pixel = 0;
      while ((ssize_t)port->colors > bytes_per_pixel) {
        port->colormap[bytes_per_pixel].error =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(port));
        bytes_per_pixel++;
      }
      for (bytes_per_pixel = 0; (ssize_t)port->colors > bytes_per_pixel;
           bytes_per_pixel++)
        port->colormap[bytes_per_pixel].bin =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(port));
      bytes_per_pixel = 0;
      while ((ssize_t)port->colors > bytes_per_pixel) {
        port->colormap[bytes_per_pixel].pixel_info =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(port));
        bytes_per_pixel++;
      }
      port->total_len = UndefinedPixelTrait;
    } else {
      next_image = (unsigned char *)AcquireQuantumMemory((size_t)isum,
                                                         sizeof(*next_image));
      if ((unsigned char *)NULL == next_image)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(port, (size_t)isum, next_image);
      next_image = (unsigned char *)RelinquishMagickMemory(next_image);
    }
  }
  entry = MagickTrue;
  isum = ReadBlobMSBLong(port);
  if (0 != isum) {
    unsigned char *magic;
    if (MagickFalse != port->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  reading image resource blocks - %.20g bytes",
                           (double)((MagickOffsetType)isum));
    magic = (unsigned char *)AcquireQuantumMemory((size_t)isum, sizeof(*magic));
    if ((unsigned char *)NULL == magic)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    rqst = ReadBlob(port, (size_t)isum, magic);
    if (((ssize_t)isum != rqst) ||
        (0 != LocaleNCompare((char *)magic, "8BIM", 4))) {
      magic = (unsigned char *)RelinquishMagickMemory(magic);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    ParseImageResourceBlocks(port, magic, (size_t)isum, &entry, sym_count);
    magic = (unsigned char *)RelinquishMagickMemory(magic);
  }
  isum = GetPSDSize(&mod, port);
  if (8 == isum) {
    isum = ReadBlobMSBLong(port);
    isum = ReadBlobMSBLong(port);
  }
  vda_name = TellBlob(port);
  substrs = MagickFalse;
  if ((1 == args->number_scenes) && (0 == args->scene) &&
      (MagickFalse != entry)) {
    if (MagickFalse != port->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  read composite only");
    substrs = MagickTrue;
  }
  if (0 == isum) {
    if (MagickFalse != port->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  image has no layers");
  } else {
    if (MagickTrue != ReadPSDLayers(port, args, &mod, substrs, sym_count)) {
      (void)CloseBlob(port);
      port = DestroyImageList(port);
      return ((Image *)NULL);
    }
    SeekBlob(port, vda_name + isum, SEEK_SET);
  }
  if (MagickFalse != args->ping) {
    (void)CloseBlob(port);
    return (GetFirstImageInList(port));
  }
  if (MagickFalse != port->debug)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  reading the precombined layer");
  if ((MagickFalse != entry) || (1 == GetImageListLength(port)))
    entry = (MagickBooleanType)ReadPSDMergedImage(args, port, &mod, sym_count);
  if ((MagickFalse == entry) && (1 == GetImageListLength(port)) &&
      (0 != isum)) {
    SeekBlob(port, vda_name, SEEK_SET);
    nb = ReadPSDLayers(port, args, &mod, MagickFalse, sym_count);
    if (MagickTrue != nb) {
      (void)CloseBlob(port);
      port = DestroyImageList(port);
      return ((Image *)NULL);
    }
  }
  if ((MagickFalse == entry) && (1 < GetImageListLength(port))) {
    Image *byte;
    SetImageAlphaChannel(port, TransparentAlphaChannel, sym_count);
    port->background_color.iov = TransparentAlpha;
    port->background_color.total_len = BlendPixelTrait;
    byte = MergeImageLayers(port, FlattenLayer, sym_count);
    ReplaceImageInList(&port, byte);
  }
  (void)CloseBlob(port);
  return (GetFirstImageInList(port));
}