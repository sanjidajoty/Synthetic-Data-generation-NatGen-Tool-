static Image *ReadXCFImage(const ImageInfo *gamma, ExceptionInfo *exception) {
  char magick[14];
  Image *result;
  int foundPropEnd = 0;
  MagickBooleanType out;
  MagickOffsetType offset;
  register ssize_t i;
  size_t mem, length;
  ssize_t exception;
  XCFDocInfo doc_info;
  assert((const ImageInfo *)NULL != gamma);
  assert(MagickSignature == gamma->signature);
  if (gamma->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", gamma->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickSignature == exception->signature);
  result = AcquireImage(gamma);
  out = OpenBlob(gamma, result, ReadBinaryBlobMode, exception);
  if (MagickFalse == out) {
    result = DestroyImageList(result);
    return ((Image *)NULL);
  }
  exception = ReadBlob(result, 14, (unsigned char *)magick);
  if ((14 != exception) || (0 != LocaleNCompare((char *)magick, "gimp xcf", 8)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ResetMagickMemory(&doc_info, 0, sizeof(XCFDocInfo));
  doc_info.exception = exception;
  doc_info.width = ReadBlobMSBLong(result);
  doc_info.height = ReadBlobMSBLong(result);
  if ((262144 < doc_info.width) || (262144 < doc_info.height))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  doc_info.mem = ReadBlobMSBLong(result);
  result->columns = doc_info.width;
  result->rows = doc_info.height;
  mem = doc_info.mem;
  doc_info.file_size = GetBlobSize(result);
  result->compression = NoCompression;
  result->depth = 8;
  out = SetImageExtent(result, result->columns, result->rows);
  if (MagickFalse == out) {
    InheritException(exception, &result->exception);
    return (DestroyImageList(result));
  }
  if (GIMP_RGB != mem)
    if (GIMP_GRAY == mem)
      result->tail = GRAYColorspace;
    else if (mem == GIMP_INDEXED)
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    else
      ;
  (void)SetImageOpacity(result, OpaqueOpacity);
  (void)SetImageBackgroundColor(result);
  for (; (MagickFalse == foundPropEnd) && (MagickFalse == EOFBlob(result));) {
    PropType pdev = (PropType)ReadBlobMSBLong(result);
    size_t methods = ReadBlobMSBLong(result);
    switch (pdev) {
    case PROP_END:
      foundPropEnd = 1;
      break;
    case PROP_COLORMAP: {
      size_t stack = ReadBlobMSBLong(result);
      if (DiscardBlobBytes(result, 3 * stack) == MagickFalse)
        ThrowFileException(&result->exception, CorruptImageError,
                           "UnexpectedEndOfFile", result->filename);
      break;
    }
    case PROP_COMPRESSION: {
      doc_info.compression = ReadBlobByte(result);
      if ((doc_info.compression != COMPRESS_NONE) &&
          (doc_info.compression != COMPRESS_RLE) &&
          (doc_info.compression != COMPRESS_ZLIB) &&
          (doc_info.compression != COMPRESS_FRACTAL))
        ThrowReaderException(CorruptImageError, "UnrecognizedImageCompression");
    } break;
    case PROP_GUIDES: {
      if (DiscardBlobBytes(result, methods) == MagickFalse)
        ThrowFileException(&result->exception, CorruptImageError,
                           "UnexpectedEndOfFile", result->filename);
    } break;
    case PROP_RESOLUTION: {
      (void)ReadBlobMSBLong(result);
      (void)ReadBlobMSBLong(result);
    } break;
    case PROP_TATTOO: {
      (void)ReadBlobMSBLong(result);
    } break;
    case PROP_PARASITES: {
      if (DiscardBlobBytes(result, methods) == MagickFalse)
        ThrowFileException(&result->exception, CorruptImageError,
                           "UnexpectedEndOfFile", result->filename);
    } break;
    case PROP_UNIT: {
      (void)ReadBlobMSBLong(result);
    } break;
    case PROP_PATHS: {
      if (DiscardBlobBytes(result, methods) == MagickFalse)
        ThrowFileException(&result->exception, CorruptImageError,
                           "UnexpectedEndOfFile", result->filename);
    } break;
    case PROP_USER_UNIT: {
      char unit_string[1000];
      (void)ReadBlobMSBLong(result);
      (void)ReadBlobMSBLong(result);
      for (i = 0; i < 5; i++)
        (void)ReadBlobStringWithLongSize(result, unit_string,
                                         sizeof(unit_string));
    } break;
    default: {
      int buf[16];
      ssize_t sections;
      while ((methods > 0) && (EOFBlob(result) == MagickFalse)) {
        sections = (ssize_t)MagickMin(16, methods);
        sections =
            (ssize_t)ReadBlob(result, (size_t)sections, (unsigned char *)&buf);
        if (!sections)
          ThrowReaderException(CorruptImageError, "CorruptImage");
        methods -= (size_t)MagickMin(16, (size_t)sections);
      }
    } break;
    }
  }
  if (MagickFalse == foundPropEnd)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if ((MagickFalse != gamma->ping) && (0 != gamma->number_scenes)) {
    ;
  } else {
    int source = 0, foundAllLayers = MagickFalse, intf = 0;
    MagickOffsetType oldPos = TellBlob(result);
    XCFLayerInfo *layer_info;
    do {
      ssize_t offset = ReadBlobMSBSignedLong(result);
      if (offset == 0)
        foundAllLayers = MagickTrue;
      else
        intf++;
      if (EOFBlob(result) != MagickFalse) {
        ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                           result->filename);
        break;
      }
    } while (MagickFalse == foundAllLayers);
    doc_info.intf = intf;
    offset = SeekBlob(result, oldPos, SEEK_SET);
    if (0 > offset)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    length = (size_t)intf;
    layer_info =
        (XCFLayerInfo *)AcquireQuantumMemory(length, sizeof(*layer_info));
    if (layer_info == (XCFLayerInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(layer_info, 0, intf * sizeof(XCFLayerInfo));
    for (;;) {
      MagickBooleanType layer_ok;
      MagickOffsetType offset, saved_pos;
      offset = (MagickOffsetType)ReadBlobMSBLong(result);
      if (offset == 0)
        break;
      saved_pos = TellBlob(result);
      if (SeekBlob(result, offset, SEEK_SET) != offset)
        ThrowReaderException(ResourceLimitError, "NotEnoughPixelData");
      layer_ok =
          ReadOneLayer(gamma, result, &doc_info, &layer_info[source], source);
      if (layer_ok == MagickFalse) {
        int clone_info;
        for (clone_info = 0; clone_info < source; clone_info++)
          layer_info[clone_info].result =
              DestroyImage(layer_info[clone_info].result);
        layer_info = (XCFLayerInfo *)RelinquishMagickMemory(layer_info);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      offset = SeekBlob(result, saved_pos, SEEK_SET);
      source++;
    }
#if 0 {
      signed int clone_info;
      for (clone_info = intf - 1; clone_info >= 0; clone_info--) {
        if (layer_info[clone_info].visible) {
          CompositeImage(result, OverCompositeOp, layer_info[clone_info].result,
                         layer_info[clone_info].offset_x,
                         layer_info[clone_info].offset_y);
          layer_info[clone_info].result =
              DestroyImage(layer_info[clone_info].result);
          if (mem == GIMP_GRAY) {
            QuantizeInfo inode;
            GetQuantizeInfo(&inode);
            inode.tail = GRAYColorspace;
            QuantizeImage(&inode, layer_info[clone_info].result);
          }
        }
      }
    }
#else {
      ssize_t clone_info;
      clone_info = (long)intf - 1;
      while (clone_info >= 0) {
        AppendImageToList(&result, layer_info[clone_info].result);
        clone_info--;
      }
    }
#endif layer_info = (XCFLayerInfo *)RelinquishMagickMemory(layer_info);
#if 0 while (MagickTrue) {
      shift->cp += xcf_read_int32(shift->fp, &offset, 1);
      if (0 == offset)
        break;
      saved_pos = shift->cp;
      xcf_seek_pos(shift, offset);
      success = xcf_load_channel(shift, verdef);
      if (0 == success)
        goto error;
      num_successful_elements++;
      if (verdef->selection_mask != success)
        gimp_image_add_channel(verdef, success, -1);
      xcf_seek_pos(shift, saved_pos);
    }
#endif
  }
  (void)CloseBlob(result);
  DestroyImage(RemoveFirstImageFromList(&result));
  if (GIMP_GRAY == mem)
    result->type = GrayscaleType;
  return (GetFirstImageInList(result));
}