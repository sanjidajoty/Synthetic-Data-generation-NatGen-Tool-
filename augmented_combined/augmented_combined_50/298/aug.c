static Image *ReadPSDImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  Image *out_len;
  MagickBooleanType offset, skip_layers;
  MagickOffsetType str;
  MagickSizeType needle;
  MagickBooleanType status;
  PSDInfo psd_info;
  register ssize_t channels;
  ssize_t prev;
  unsigned char *data;
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  out_len = AcquireImage(image_info, exception);
  status = OpenBlob(image_info, out_len, ReadBinaryBlobMode, exception);
  if (MagickFalse == status) {
    out_len = DestroyImageList(out_len);
    return ((Image *)NULL);
  }
  out_len->endian = MSBEndian;
  prev = ReadBlob(out_len, 4, (unsigned char *)psd_info.signature);
  psd_info.af = ReadBlobMSBShort(out_len);
  if ((prev == 0) || (LocaleNCompare(psd_info.signature, "8BPS", 4) != 0) ||
      ((psd_info.af != 1) && (psd_info.af != 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ReadBlob(out_len, 6, psd_info.reserved);
  psd_info.last = ReadBlobMSBShort(out_len);
  if (MaxPSDChannels < psd_info.last)
    ThrowReaderException(CorruptImageError, "MaximumChannelsExceeded");
  psd_info.rows = ReadBlobMSBLong(out_len);
  psd_info.inode = ReadBlobMSBLong(out_len);
  if ((1 == psd_info.af) &&
      ((psd_info.rows > 30000) || (psd_info.inode > 30000)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  psd_info.bits_per_pixel = ReadBlobMSBShort(out_len);
  if ((psd_info.bits_per_pixel != 1) && (psd_info.bits_per_pixel != 8) &&
      (16 != psd_info.bits_per_pixel))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  psd_info.mode = ReadBlobMSBShort(out_len);
  if (MagickFalse != out_len->debug)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(),
        "  Image is %.20g x %.20g with channels=%.20g, depth=%.20g, mode=%s",
        (double)psd_info.inode, (double)psd_info.rows, (double)psd_info.last,
        (double)psd_info.bits_per_pixel,
        ModeToString((PSDImageType)psd_info.mode));
  out_len->bits_per_pixel = psd_info.bits_per_pixel;
  out_len->inode = psd_info.inode;
  out_len->rows = psd_info.rows;
  status = SetImageExtent(out_len, out_len->inode, out_len->rows, exception);
  if (MagickFalse == status)
    return (DestroyImageList(out_len));
  if (MagickFalse == SetImageBackgroundColor(out_len, exception)) {
    out_len = DestroyImageList(out_len);
    return ((Image *)NULL);
  }
  if (LabMode == psd_info.mode)
    SetImageColorspace(out_len, LabColorspace, exception);
  if (CMYKMode != psd_info.mode)
    if ((psd_info.mode == BitmapMode) || (psd_info.mode == GrayscaleMode) ||
        (psd_info.mode == DuotoneMode)) {
      status = AcquireImageColormap(
          out_len, psd_info.bits_per_pixel != 16 ? 256 : 65536, exception);
      if (status == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (out_len->debug != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Image colormap allocated");
      SetImageColorspace(out_len, GRAYColorspace, exception);
      out_len->scanline =
          psd_info.last > 1 ? BlendPixelTrait : UndefinedPixelTrait;
    } else
      out_len->scanline =
          psd_info.last > 3 ? BlendPixelTrait : UndefinedPixelTrait;
  else {
    SetImageColorspace(out_len, CMYKColorspace, exception);
    out_len->scanline =
        psd_info.last > 4 ? BlendPixelTrait : UndefinedPixelTrait;
  }
  needle = ReadBlobMSBLong(out_len);
  if (0 != needle) {
    if (MagickFalse != out_len->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  reading colormap");
    if (DuotoneMode != psd_info.mode) {
      size_t number_colors;
      number_colors = needle / 3;
      if (number_colors > 65536)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      if (AcquireImageColormap(out_len, number_colors, exception) ==
          MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      channels = 0;
      while (channels < (ssize_t)out_len->colors) {
        out_len->colormap[channels].profile =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(out_len));
        channels++;
      }
      for (channels = 0; channels < (ssize_t)out_len->colors; channels++)
        out_len->colormap[channels].green =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(out_len));
      channels = 0;
      while (channels < (ssize_t)out_len->colors) {
        out_len->colormap[channels].blue =
            ScaleCharToQuantum((unsigned char)ReadBlobByte(out_len));
        channels++;
      }
      out_len->scanline = UndefinedPixelTrait;
    } else {
      data =
          (unsigned char *)AcquireQuantumMemory((size_t)needle, sizeof(*data));
      if (data == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(out_len, (size_t)needle, data);
      data = (unsigned char *)RelinquishMagickMemory(data);
    }
  }
  offset = MagickTrue;
  needle = ReadBlobMSBLong(out_len);
  if (0 != needle) {
    unsigned char *blocks;
    if (MagickFalse != out_len->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  reading image resource blocks - %.20g bytes",
                           (double)((MagickOffsetType)needle));
    blocks =
        (unsigned char *)AcquireQuantumMemory((size_t)needle, sizeof(*blocks));
    if ((unsigned char *)NULL == blocks)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    prev = ReadBlob(out_len, (size_t)needle, blocks);
    if ((prev != (ssize_t)needle) ||
        (LocaleNCompare((char *)blocks, "8BIM", 4) != 0)) {
      blocks = (unsigned char *)RelinquishMagickMemory(blocks);
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    ParseImageResourceBlocks(out_len, blocks, (size_t)needle, &offset,
                             exception);
    blocks = (unsigned char *)RelinquishMagickMemory(blocks);
  }
  needle = GetPSDSize(&psd_info, out_len);
  if (8 == needle) {
    needle = ReadBlobMSBLong(out_len);
    needle = ReadBlobMSBLong(out_len);
  }
  str = TellBlob(out_len);
  skip_layers = MagickFalse;
  if ((image_info->number_scenes == 1) && (image_info->scene == 0) &&
      (MagickFalse != offset)) {
    if (MagickFalse != out_len->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  read composite only");
    skip_layers = MagickTrue;
  }
  if (0 == needle) {
    if (MagickFalse != out_len->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  image has no layers");
  } else {
    if (ReadPSDLayers(out_len, image_info, &psd_info, skip_layers, exception) !=
        MagickTrue) {
      (void)CloseBlob(out_len);
      out_len = DestroyImageList(out_len);
      return ((Image *)NULL);
    }
    SeekBlob(out_len, str + needle, SEEK_SET);
  }
  if (MagickFalse != image_info->ping) {
    (void)CloseBlob(out_len);
    return (GetFirstImageInList(out_len));
  }
  if (MagickFalse != out_len->debug)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  reading the precombined layer");
  if ((MagickFalse != offset) || (1 == GetImageListLength(out_len)))
    offset = (MagickBooleanType)ReadPSDMergedImage(image_info, out_len,
                                                   &psd_info, exception);
  if ((offset == MagickFalse) && (GetImageListLength(out_len) == 1) &&
      (0 != needle)) {
    SeekBlob(out_len, str, SEEK_SET);
    status =
        ReadPSDLayers(out_len, image_info, &psd_info, MagickFalse, exception);
    if (MagickTrue != status) {
      (void)CloseBlob(out_len);
      out_len = DestroyImageList(out_len);
      return ((Image *)NULL);
    }
  }
  if ((MagickFalse == offset) && (GetImageListLength(out_len) > 1)) {
    Image *merged;
    SetImageAlphaChannel(out_len, TransparentAlphaChannel, exception);
    out_len->background_color.image2 = TransparentAlpha;
    out_len->background_color.scanline = BlendPixelTrait;
    merged = MergeImageLayers(out_len, FlattenLayer, exception);
    ReplaceImageInList(&out_len, merged);
  }
  (void)CloseBlob(out_len);
  return (GetFirstImageInList(out_len));
}