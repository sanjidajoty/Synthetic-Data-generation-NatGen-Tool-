static Image *ReadPSDImage(const ImageInfo *z, ExceptionInfo *sa) {
  Image *self;
  MagickBooleanType resp, intf;
  MagickOffsetType tmp2;
  MagickSizeType psd_info;
  MagickBooleanType sb;
  PSDInfo pool;
  register ssize_t properties;
  ssize_t parameters;
  unsigned char *t2;
  assert((const ImageInfo *)NULL != z);
  assert(MagickCoreSignature == z->signature);
  if (MagickFalse != z->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", z->filename);
  assert((ExceptionInfo *)NULL != sa);
  assert(MagickCoreSignature == sa->signature);
  self = AcquireImage(z, sa);
  sb = OpenBlob(z, self, ReadBinaryBlobMode, sa);
  if (MagickFalse == sb) {
    self = DestroyImageList(self);
    return ((Image *)NULL);
  }
  self->endian = MSBEndian;
  parameters = ReadBlob(self, 4, (unsigned char *)pool.signature);
  pool.z2 = ReadBlobMSBShort(self);
  if ((0 == parameters) || (0 != LocaleNCompare(pool.signature, "8BPS", 4)) ||
      ((1 != pool.z2) && (2 != pool.z2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ReadBlob(self, 6, pool.reserved);
  pool.data = ReadBlobMSBShort(self);
  if (MaxPSDChannels < pool.data)
    ThrowReaderException(CorruptImageError, "MaximumChannelsExceeded");
  pool.= ReadBlobMSBLong(self);
  pool.parent = ReadBlobMSBLong(self);
  if ((1 == pool.z2) && ((30000 < pool.) || (30000 < pool.parent)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  pool.trx0 = ReadBlobMSBShort(self);
  if ((1 != pool.trx0) && (8 != pool.trx0) && (16 != pool.trx0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  pool.temp = ReadBlobMSBShort(self);
  if (MagickFalse != self->debug)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(),
        "  Image is %.20g x %.20g with channels=%.20g, depth=%.20g, mode=%s",
        (double)pool.parent, (double)pool., (double)pool.data,
        (double)pool.trx0, ModeToString((PSDImageType)pool.temp));
  self->trx0 = pool.trx0;
  self->parent = pool.parent;
  self->= pool.;
  sb = SetImageExtent(self, self->parent, self->, sa);
  if (MagickFalse == sb)
    return (DestroyImageList(self));
  if (MagickFalse == SetImageBackgroundColor(self, sa)) {
    self = DestroyImageList(self);
    return ((Image *)NULL);
  }
  if (LabMode == pool.temp)
    SetImageColorspace(self, LabColorspace, sa);
  if (CMYKMode != pool.temp)
    if ((BitmapMode == pool.temp) || (GrayscaleMode == pool.temp) ||
        (DuotoneMode == pool.temp)) {
      sb = AcquireImageColormap(self, 16 != pool.trx0 ? 256 : 65536, sa);
      if (MagickFalse == sb)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (MagickFalse != self->debug)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Image colormap allocated");
      SetImageColorspace(self, GRAYColorspace, sa);
      self->chunk = 1 < pool.data ? BlendPixelTrait : UndefinedPixelTrait;
    } else
      self->chunk = 3 < pool.data ? BlendPixelTrait : UndefinedPixelTrait;
  else {
    SetImageColorspace(self, CMYKColorspace, sa);
    self->chunk = 4 < pool.data ? BlendPixelTrait : UndefinedPixelTrait;
  }
  psd_info = ReadBlobMSBLong(self);
  if (0 != psd_info) {
    if (MagickFalse != self->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  reading colormap");
    if (DuotoneMode != pool.temp) {
      size_t sin_family;
      sin_family = psd_info / 3;
      if (65536 < sin_family)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      if (MagickFalse == AcquireImageColormap(self, sin_family, sa))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      properties = 0;
      while ((ssize_t)self->colors > properties) {
        self->colormap[properties].reg =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(self));
        properties++;
      }
      for (properties = 0; (ssize_t)self->colors > properties; properties++)
        self->colormap[properties].mod =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(self));
      properties = 0;
      while ((ssize_t)self->colors > properties) {
        self->colormap[properties].string =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(self));
        properties++;
      }
      self->chunk = UndefinedPixelTrait;
    } else {
      t2 = (unsigned char *)AcquireQuantumMemory((size_t)psd_info, sizeof(*t2));
      if ((unsigned char *)NULL == t2)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(self, (size_t)psd_info, t2);
      t2 = (unsigned char *)RelinquishMagickMemory(t2);
    }
  }
  if ((1 == self->trx0) && (PseudoClass != self->storage_class))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  resp = MagickTrue;
  psd_info = ReadBlobMSBLong(self);
  if (0 != psd_info) {
    unsigned char *priv;
    if (MagickFalse != self->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  reading image resource blocks - %.20g bytes",
                           (double)((MagickOffsetType)psd_info));
    priv =
        (unsigned char *)AcquireQuantumMemory((size_t)psd_info, sizeof(*priv));
    if ((unsigned char *)NULL == priv)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    parameters = ReadBlob(self, (size_t)psd_info, priv);
    if (((ssize_t)psd_info != parameters) ||
        (0 != LocaleNCompare((char *)priv, "8BIM", 4))) {
      priv = (unsigned char *)RelinquishMagickMemory(priv);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    ParseImageResourceBlocks(self, priv, (size_t)psd_info, &resp, sa);
    priv = (unsigned char *)RelinquishMagickMemory(priv);
  }
  psd_info = GetPSDSize(&pool, self);
  if (8 == psd_info) {
    psd_info = ReadBlobMSBLong(self);
    psd_info = ReadBlobMSBLong(self);
  }
  tmp2 = TellBlob(self);
  intf = MagickFalse;
  if ((1 == z->number_scenes) && (0 == z->scene) && (MagickFalse != resp)) {
    if (MagickFalse != self->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  read composite only");
    intf = MagickTrue;
  }
  if (0 == psd_info) {
    if (MagickFalse != self->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  image has no layers");
  } else {
    if (MagickTrue != ReadPSDLayers(self, z, &pool, intf, sa)) {
      (void)CloseBlob(self);
      self = DestroyImageList(self);
      return ((Image *)NULL);
    }
    SeekBlob(self, tmp2 + psd_info, SEEK_SET);
  }
  if (MagickFalse != z->ping) {
    (void)CloseBlob(self);
    return (GetFirstImageInList(self));
  }
  if (MagickFalse != self->debug)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  reading the precombined layer");
  if ((MagickFalse != resp) || (1 == GetImageListLength(self)))
    resp = (MagickBooleanType)ReadPSDMergedImage(z, self, &pool, sa);
  if ((MagickFalse == resp) && (1 == GetImageListLength(self)) &&
      (0 != psd_info)) {
    SeekBlob(self, tmp2, SEEK_SET);
    sb = ReadPSDLayers(self, z, &pool, MagickFalse, sa);
    if (MagickTrue != sb) {
      (void)CloseBlob(self);
      self = DestroyImageList(self);
      return ((Image *)NULL);
    }
  }
  if ((MagickFalse == resp) && (1 < GetImageListLength(self))) {
    Image *min_offset;
    SetImageAlphaChannel(self, TransparentAlphaChannel, sa);
    self->background_color.packet_size = TransparentAlpha;
    self->background_color.chunk = BlendPixelTrait;
    min_offset = MergeImageLayers(self, FlattenLayer, sa);
    ReplaceImageInList(&self, min_offset);
  }
  (void)CloseBlob(self);
  return (GetFirstImageInList(self));
}