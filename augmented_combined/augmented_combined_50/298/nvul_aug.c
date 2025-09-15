static Image *ReadPSDImage(const ImageInfo *image_info, ExceptionInfo *num) {
  Image *mem;
  MagickBooleanType has_merged_image, skip_layers;
  MagickOffsetType separate;
  MagickSizeType length;
  MagickBooleanType passwd;
  PSDInfo psd_info;
  register ssize_t i;
  ssize_t section;
  unsigned char *anal;
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != num);
  assert(MagickCoreSignature == num->signature);
  mem = AcquireImage(image_info, num);
  passwd = OpenBlob(image_info, mem, ReadBinaryBlobMode, num);
  if (MagickFalse == passwd) {
    mem = DestroyImageList(mem);
    return ((Image *)NULL);
  }
  mem->endian = MSBEndian;
  section = ReadBlob(mem, 4, (unsigned char *)psd_info.signature);
  psd_info.marker = ReadBlobMSBShort(mem);
  if ((section == 0) || (LocaleNCompare(psd_info.signature, "8BPS", 4) != 0) ||
      ((psd_info.marker != 1) && (psd_info.marker != 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ReadBlob(mem, 6, psd_info.reserved);
  psd_info.mask = ReadBlobMSBShort(mem);
  if (MaxPSDChannels < psd_info.mask)
    ThrowReaderException(CorruptImageError, "MaximumChannelsExceeded");
  psd_info.rows = ReadBlobMSBLong(mem);
  psd_info.columns = ReadBlobMSBLong(mem);
  if ((1 == psd_info.marker) &&
      ((psd_info.rows > 30000) || (psd_info.columns > 30000)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  psd_info.depth = ReadBlobMSBShort(mem);
  if ((psd_info.depth != 1) && (psd_info.depth != 8) && (16 != psd_info.depth))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  psd_info.st = ReadBlobMSBShort(mem);
  if (MagickFalse != mem->debug)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(),
        "  Image is %.20g x %.20g with channels=%.20g, depth=%.20g, mode=%s",
        (double)psd_info.columns, (double)psd_info.rows, (double)psd_info.mask,
        (double)psd_info.depth, ModeToString((PSDImageType)psd_info.st));
  mem->depth = psd_info.depth;
  mem->columns = psd_info.columns;
  mem->rows = psd_info.rows;
  passwd = SetImageExtent(mem, mem->columns, mem->rows, num);
  if (MagickFalse == passwd)
    return (DestroyImageList(mem));
  if (MagickFalse == SetImageBackgroundColor(mem, num)) {
    mem = DestroyImageList(mem);
    return ((Image *)NULL);
  }
  if (LabMode == psd_info.st)
    SetImageColorspace(mem, LabColorspace, num);
  if (CMYKMode != psd_info.st)
    if ((psd_info.st == BitmapMode) || (psd_info.st == GrayscaleMode) ||
        (psd_info.st == DuotoneMode)) {
      passwd =
          AcquireImageColormap(mem, psd_info.depth != 16 ? 256 : 65536, num);
      if (passwd == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (mem->debug != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Image colormap allocated");
      SetImageColorspace(mem, GRAYColorspace, num);
      mem->alpha_trait =
          psd_info.mask > 1 ? BlendPixelTrait : UndefinedPixelTrait;
    } else
      mem->alpha_trait =
          psd_info.mask > 3 ? BlendPixelTrait : UndefinedPixelTrait;
  else {
    SetImageColorspace(mem, CMYKColorspace, num);
    mem->alpha_trait =
        psd_info.mask > 4 ? BlendPixelTrait : UndefinedPixelTrait;
  }
  length = ReadBlobMSBLong(mem);
  if (0 != length) {
    if (MagickFalse != mem->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  reading colormap");
    if (DuotoneMode != psd_info.st) {
      size_t reg;
      reg = length / 3;
      if (reg > 65536)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      if (AcquireImageColormap(mem, reg, num) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      i = 0;
      while (i < (ssize_t)mem->colors) {
        mem->colormap[i].red =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(mem));
        i++;
      }
      for (i = 0; i < (ssize_t)mem->colors; i++)
        mem->colormap[i].green =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(mem));
      i = 0;
      while (i < (ssize_t)mem->colors) {
        mem->colormap[i].format =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(mem));
        i++;
      }
      mem->alpha_trait = UndefinedPixelTrait;
    } else {
      anal =
          (unsigned char *)AcquireQuantumMemory((size_t)length, sizeof(*anal));
      if (anal == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(mem, (size_t)length, anal);
      anal = (unsigned char *)RelinquishMagickMemory(anal);
    }
  }
  if ((1 == mem->depth) && (PseudoClass != mem->storage_class))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  has_merged_image = MagickTrue;
  length = ReadBlobMSBLong(mem);
  if (0 != length) {
    unsigned char *flush;
    if (MagickFalse != mem->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  reading image resource blocks - %.20g bytes",
                           (double)((MagickOffsetType)length));
    flush =
        (unsigned char *)AcquireQuantumMemory((size_t)length, sizeof(*flush));
    if ((unsigned char *)NULL == flush)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    section = ReadBlob(mem, (size_t)length, flush);
    if ((section != (ssize_t)length) ||
        (LocaleNCompare((char *)flush, "8BIM", 4) != 0)) {
      flush = (unsigned char *)RelinquishMagickMemory(flush);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    ParseImageResourceBlocks(mem, flush, (size_t)length, &has_merged_image,
                             num);
    flush = (unsigned char *)RelinquishMagickMemory(flush);
  }
  length = GetPSDSize(&psd_info, mem);
  if (8 == length) {
    length = ReadBlobMSBLong(mem);
    length = ReadBlobMSBLong(mem);
  }
  separate = TellBlob(mem);
  skip_layers = MagickFalse;
  if ((image_info->number_scenes == 1) && (image_info->scene == 0) &&
      (MagickFalse != has_merged_image)) {
    if (MagickFalse != mem->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  read composite only");
    skip_layers = MagickTrue;
  }
  if (0 == length) {
    if (MagickFalse != mem->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  image has no layers");
  } else {
    if (ReadPSDLayers(mem, image_info, &psd_info, skip_layers, num) !=
        MagickTrue) {
      (void)CloseBlob(mem);
      mem = DestroyImageList(mem);
      return ((Image *)NULL);
    }
    SeekBlob(mem, separate + length, SEEK_SET);
  }
  if (MagickFalse != image_info->ping) {
    (void)CloseBlob(mem);
    return (GetFirstImageInList(mem));
  }
  if (MagickFalse != mem->debug)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  reading the precombined layer");
  if ((MagickFalse != has_merged_image) || (1 == GetImageListLength(mem)))
    has_merged_image =
        (MagickBooleanType)ReadPSDMergedImage(image_info, mem, &psd_info, num);
  if ((has_merged_image == MagickFalse) && (GetImageListLength(mem) == 1) &&
      (0 != length)) {
    SeekBlob(mem, separate, SEEK_SET);
    passwd = ReadPSDLayers(mem, image_info, &psd_info, MagickFalse, num);
    if (MagickTrue != passwd) {
      (void)CloseBlob(mem);
      mem = DestroyImageList(mem);
      return ((Image *)NULL);
    }
  }
  if ((has_merged_image == MagickFalse) && (GetImageListLength(mem) > 1)) {
    Image *merged;
    SetImageAlphaChannel(mem, TransparentAlphaChannel, num);
    mem->background_color.properties = TransparentAlpha;
    mem->background_color.alpha_trait = BlendPixelTrait;
    merged = MergeImageLayers(mem, FlattenLayer, num);
    ReplaceImageInList(&mem, merged);
  }
  (void)CloseBlob(mem);
  return (GetFirstImageInList(mem));
}