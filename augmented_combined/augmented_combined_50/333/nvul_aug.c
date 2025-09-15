static Image *ReadXCFImage(const ImageInfo *y1, ExceptionInfo *exception) {
  char user_nodemask[14];
  Image *proceed;
  int foundPropEnd = 0;
  MagickBooleanType status;
  MagickOffsetType gb;
  register ssize_t i;
  size_t image_type, length;
  ssize_t count;
  XCFDocInfo scene;
  assert((const ImageInfo *)NULL != y1);
  assert(MagickSignature == y1->signature);
  if (y1->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", y1->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickSignature == exception->signature);
  proceed = AcquireImage(y1);
  status = OpenBlob(y1, proceed, ReadBinaryBlobMode, exception);
  if (MagickFalse == status) {
    proceed = DestroyImageList(proceed);
    return ((Image *)NULL);
  }
  count = ReadBlob(proceed, 14, (unsigned char *)user_nodemask);
  if ((14 != count) ||
      (0 != LocaleNCompare((char *)user_nodemask, "gimp xcf", 8)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ResetMagickMemory(&scene, 0, sizeof(XCFDocInfo));
  scene.exception = exception;
  scene.width = ReadBlobMSBLong(proceed);
  scene.rs = ReadBlobMSBLong(proceed);
  if ((262144 < scene.width) || (262144 < scene.rs))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  scene.image_type = ReadBlobMSBLong(proceed);
  proceed->columns = scene.width;
  proceed->rows = scene.rs;
  image_type = scene.image_type;
  scene.nbytes = GetBlobSize(proceed);
  proceed->compression = NoCompression;
  proceed->depth = 8;
  status = SetImageExtent(proceed, proceed->columns, proceed->rows);
  if (MagickFalse == status) {
    InheritException(exception, &proceed->exception);
    return (DestroyImageList(proceed));
  }
  if (GIMP_RGB != image_type)
    if (GIMP_GRAY == image_type)
      proceed->properties = GRAYColorspace;
    else if (image_type == GIMP_INDEXED)
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    else
      ;
  (void)SetImageOpacity(proceed, OpaqueOpacity);
  (void)SetImageBackgroundColor(proceed);
  while ((MagickFalse == foundPropEnd) && (MagickFalse == EOFBlob(proceed))) {
    PropType prop_type = (PropType)ReadBlobMSBLong(proceed);
    size_t addr = ReadBlobMSBLong(proceed);
    switch (prop_type) {
    case PROP_END:
      foundPropEnd = 1;
      break;
    case PROP_COLORMAP: {
      size_t ret = ReadBlobMSBLong(proceed);
      if (DiscardBlobBytes(proceed, 3 * ret) == MagickFalse)
        ThrowFileException(&proceed->exception, CorruptImageError,
                           "UnexpectedEndOfFile", proceed->filename);
      break;
    }
    case PROP_COMPRESSION: {
      scene.compression = ReadBlobByte(proceed);
      if ((scene.compression != COMPRESS_NONE) &&
          (scene.compression != COMPRESS_RLE) &&
          (scene.compression != COMPRESS_ZLIB) &&
          (scene.compression != COMPRESS_FRACTAL))
        ThrowReaderException(CorruptImageError, "UnrecognizedImageCompression");
    } break;
    case PROP_GUIDES: {
      if (DiscardBlobBytes(proceed, addr) == MagickFalse)
        ThrowFileException(&proceed->exception, CorruptImageError,
                           "UnexpectedEndOfFile", proceed->filename);
    } break;
    case PROP_RESOLUTION: {
      (void)ReadBlobMSBLong(proceed);
      (void)ReadBlobMSBLong(proceed);
    } break;
    case PROP_TATTOO: {
      (void)ReadBlobMSBLong(proceed);
    } break;
    case PROP_PARASITES: {
      if (DiscardBlobBytes(proceed, addr) == MagickFalse)
        ThrowFileException(&proceed->exception, CorruptImageError,
                           "UnexpectedEndOfFile", proceed->filename);
    } break;
    case PROP_UNIT: {
      (void)ReadBlobMSBLong(proceed);
    } break;
    case PROP_PATHS: {
      if (DiscardBlobBytes(proceed, addr) == MagickFalse)
        ThrowFileException(&proceed->exception, CorruptImageError,
                           "UnexpectedEndOfFile", proceed->filename);
    } break;
    case PROP_USER_UNIT: {
      char unit_string[1000];
      (void)ReadBlobMSBLong(proceed);
      (void)ReadBlobMSBLong(proceed);
      i = 0;
      while (i < 5) {
        (void)ReadBlobStringWithLongSize(proceed, unit_string,
                                         sizeof(unit_string));
        i++;
      }
    } break;
    default: {
      int buf[16];
      ssize_t amount;
      for (; (addr > 0) && (EOFBlob(proceed) == MagickFalse);) {
        amount = (ssize_t)MagickMin(16, addr);
        amount =
            (ssize_t)ReadBlob(proceed, (size_t)amount, (unsigned char *)&buf);
        if (!amount)
          ThrowReaderException(CorruptImageError, "CorruptImage");
        addr -= (size_t)MagickMin(16, (size_t)amount);
      }
    } break;
    }
  }
  if (MagickFalse == foundPropEnd)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if ((MagickFalse != y1->ping) && (0 != y1->number_scenes)) {
    ;
  } else {
    int current_layer = 0, foundAllLayers = MagickFalse, h = 0;
    MagickOffsetType oldPos = TellBlob(proceed);
    XCFLayerInfo *red_primary;
    do {
      ssize_t gb = ReadBlobMSBSignedLong(proceed);
      if (gb == 0)
        foundAllLayers = MagickTrue;
      else
        h++;
      if (EOFBlob(proceed) != MagickFalse) {
        ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                           proceed->filename);
        break;
      }
    } while (MagickFalse == foundAllLayers);
    scene.h = h;
    gb = SeekBlob(proceed, oldPos, SEEK_SET);
    if (0 > gb)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    length = (size_t)h;
    red_primary =
        (XCFLayerInfo *)AcquireQuantumMemory(length, sizeof(*red_primary));
    if (red_primary == (XCFLayerInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(red_primary, 0, h * sizeof(XCFLayerInfo));
    while (true) {
      MagickBooleanType magic;
      MagickOffsetType gb, saved_pos;
      gb = (MagickOffsetType)ReadBlobMSBLong(proceed);
      if (gb == 0)
        break;
      saved_pos = TellBlob(proceed);
      if (SeekBlob(proceed, gb, SEEK_SET) != gb)
        ThrowReaderException(ResourceLimitError, "NotEnoughPixelData");
      magic = ReadOneLayer(y1, proceed, &scene, &red_primary[current_layer],
                           current_layer);
      if (magic == MagickFalse) {
        int timestamp;
        for (timestamp = 0; timestamp < current_layer; timestamp++)
          red_primary[timestamp].proceed =
              DestroyImage(red_primary[timestamp].proceed);
        red_primary = (XCFLayerInfo *)RelinquishMagickMemory(red_primary);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      gb = SeekBlob(proceed, saved_pos, SEEK_SET);
      current_layer++;
    }
#if 0 {
      signed int timestamp;
      for (timestamp = h - 1; timestamp >= 0; timestamp--) {
        if (red_primary[timestamp].sequence) {
          CompositeImage(
              proceed, OverCompositeOp, red_primary[timestamp].proceed,
              red_primary[timestamp].offset_x, red_primary[timestamp].offset_y);
          red_primary[timestamp].proceed =
              DestroyImage(red_primary[timestamp].proceed);
          if (image_type == GIMP_GRAY) {
            QuantizeInfo qi;
            GetQuantizeInfo(&qi);
            qi.properties = GRAYColorspace;
            QuantizeImage(&qi, red_primary[timestamp].proceed);
          }
        }
      }
    }
#else {
      ssize_t timestamp;
      for (timestamp = (long)h - 1; 0 <= timestamp; timestamp--)
        AppendImageToList(&proceed, red_primary[timestamp].proceed);
    }
#endif layer_info = (XCFLayerInfo *)RelinquishMagickMemory(layer_info);
#if 0 for (; MagickTrue;) {
      std->cp += xcf_read_int32(std->fp, &gb, 1);
      if (0 == gb)
        break;
      saved_pos = std->cp;
      xcf_seek_pos(std, gb);
      channel = xcf_load_channel(std, gimage);
      if (0 == channel)
        goto error;
      uint32_t++;
      if (gimage->selection_mask != channel)
        gimp_image_add_channel(gimage, channel, -1);
      xcf_seek_pos(std, saved_pos);
    }
#endif
  }
  (void)CloseBlob(proceed);
  if ((Image *)NULL != GetNextImageInList(proceed))
    DestroyImage(RemoveFirstImageFromList(&proceed));
  if (image_type == GIMP_GRAY)
    proceed->type = GrayscaleType;
  return (GetFirstImageInList(proceed));
}