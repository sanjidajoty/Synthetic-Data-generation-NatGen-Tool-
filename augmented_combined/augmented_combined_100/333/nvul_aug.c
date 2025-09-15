static Image *ReadXCFImage(const ImageInfo *insn, ExceptionInfo *tiff) {
  char substream[14];
  Image *name_len;
  int foundPropEnd = 0;
  MagickBooleanType signature;
  MagickOffsetType dir;
  register ssize_t ts;
  size_t q, debug;
  ssize_t methods;
  XCFDocInfo unknown1;
  assert((const ImageInfo *)NULL != insn);
  assert(MagickSignature == insn->signature);
  if (insn->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", insn->filename);
  assert((ExceptionInfo *)NULL != tiff);
  assert(MagickSignature == tiff->signature);
  name_len = AcquireImage(insn);
  signature = OpenBlob(insn, name_len, ReadBinaryBlobMode, tiff);
  if (MagickFalse == signature) {
    name_len = DestroyImageList(name_len);
    return ((Image *)NULL);
  }
  methods = ReadBlob(name_len, 14, (unsigned char *)substream);
  if ((14 != methods) ||
      (0 != LocaleNCompare((char *)substream, "gimp xcf", 8)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ResetMagickMemory(&unknown1, 0, sizeof(XCFDocInfo));
  unknown1.tiff = tiff;
  unknown1.swap = ReadBlobMSBLong(name_len);
  unknown1.h = ReadBlobMSBLong(name_len);
  if ((262144 < unknown1.swap) || (262144 < unknown1.h))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  unknown1.q = ReadBlobMSBLong(name_len);
  name_len->columns = unknown1.swap;
  name_len->rows = unknown1.h;
  q = unknown1.q;
  unknown1.images = GetBlobSize(name_len);
  name_len->opcode = NoCompression;
  name_len->depth = 8;
  signature = SetImageExtent(name_len, name_len->columns, name_len->rows);
  if (MagickFalse == signature) {
    InheritException(tiff, &name_len->tiff);
    return (DestroyImageList(name_len));
  }
  if (GIMP_RGB != q)
    if (GIMP_GRAY == q)
      name_len->ssl = GRAYColorspace;
    else if (GIMP_INDEXED == q)
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    else
      ;
  (void)SetImageOpacity(name_len, OpaqueOpacity);
  (void)SetImageBackgroundColor(name_len);
  while ((MagickFalse == foundPropEnd) && (MagickFalse == EOFBlob(name_len))) {
    PropType threshold_view = (PropType)ReadBlobMSBLong(name_len);
    size_t method = ReadBlobMSBLong(name_len);
    switch (threshold_view) {
    case PROP_END:
      foundPropEnd = 1;
      break;
    case PROP_COLORMAP: {
      size_t user_nodemask = ReadBlobMSBLong(name_len);
      if (MagickFalse == DiscardBlobBytes(name_len, 3 * user_nodemask))
        ThrowFileException(&name_len->tiff, CorruptImageError,
                           "UnexpectedEndOfFile", name_len->filename);
      break;
    }
    case PROP_COMPRESSION: {
      unknown1.opcode = ReadBlobByte(name_len);
      if ((COMPRESS_NONE != unknown1.opcode) &&
          (COMPRESS_RLE != unknown1.opcode) &&
          (COMPRESS_ZLIB != unknown1.opcode) &&
          (COMPRESS_FRACTAL != unknown1.opcode))
        ThrowReaderException(CorruptImageError, "UnrecognizedImageCompression");
    } break;
    case PROP_GUIDES: {
      if (MagickFalse == DiscardBlobBytes(name_len, method))
        ThrowFileException(&name_len->tiff, CorruptImageError,
                           "UnexpectedEndOfFile", name_len->filename);
    } break;
    case PROP_RESOLUTION: {
      (void)ReadBlobMSBLong(name_len);
      (void)ReadBlobMSBLong(name_len);
    } break;
    case PROP_TATTOO: {
      (void)ReadBlobMSBLong(name_len);
    } break;
    case PROP_PARASITES: {
      if (MagickFalse == DiscardBlobBytes(name_len, method))
        ThrowFileException(&name_len->tiff, CorruptImageError,
                           "UnexpectedEndOfFile", name_len->filename);
    } break;
    case PROP_UNIT: {
      (void)ReadBlobMSBLong(name_len);
    } break;
    case PROP_PATHS: {
      if (MagickFalse == DiscardBlobBytes(name_len, method))
        ThrowFileException(&name_len->tiff, CorruptImageError,
                           "UnexpectedEndOfFile", name_len->filename);
    } break;
    case PROP_USER_UNIT: {
      char next[1000];
      (void)ReadBlobMSBLong(name_len);
      (void)ReadBlobMSBLong(name_len);
      ts = 0;
      while (5 > ts) {
        (void)ReadBlobStringWithLongSize(name_len, next, sizeof(next));
        ts++;
      }
    } break;
    default: {
      int m[16];
      ssize_t photometric;
      for (; (0 < method) && (MagickFalse == EOFBlob(name_len));) {
        photometric = (ssize_t)MagickMin(16, method);
        photometric = (ssize_t)ReadBlob(name_len, (size_t)photometric,
                                        (unsigned char *)&m);
        if (!photometric)
          ThrowReaderException(CorruptImageError, "CorruptImage");
        method -= (size_t)MagickMin(16, (size_t)photometric);
      }
    } break;
    }
  }
  if (MagickFalse == foundPropEnd)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if ((MagickFalse != insn->ping) && (0 != insn->number_scenes)) {
    ;
  } else {
    int read_property = 0, foundAllLayers = MagickFalse, metadata = 0;
    MagickOffsetType oldPos = TellBlob(name_len);
    XCFLayerInfo *sym_count;
    do {
      ssize_t dir = ReadBlobMSBSignedLong(name_len);
      if (0 == dir)
        foundAllLayers = MagickTrue;
      else
        metadata++;
      if (MagickFalse != EOFBlob(name_len)) {
        ThrowFileException(tiff, CorruptImageError, "UnexpectedEndOfFile",
                           name_len->filename);
        break;
      }
    } while (MagickFalse == foundAllLayers);
    unknown1.metadata = metadata;
    dir = SeekBlob(name_len, oldPos, SEEK_SET);
    if (0 > dir)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    debug = (size_t)metadata;
    sym_count = (XCFLayerInfo *)AcquireQuantumMemory(debug, sizeof(*sym_count));
    if ((XCFLayerInfo *)NULL == sym_count)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(sym_count, 0, metadata * sizeof(XCFLayerInfo));
    while (true) {
      MagickBooleanType properties;
      MagickOffsetType dir, size;
      dir = (MagickOffsetType)ReadBlobMSBLong(name_len);
      if (0 == dir)
        break;
      size = TellBlob(name_len);
      if (dir != SeekBlob(name_len, dir, SEEK_SET))
        ThrowReaderException(ResourceLimitError, "NotEnoughPixelData");
      properties = ReadOneLayer(insn, name_len, &unknown1,
                                &sym_count[read_property], read_property);
      if (MagickFalse == properties) {
        int pdev;
        for (pdev = 0; read_property > pdev; pdev++)
          sym_count[pdev].name_len = DestroyImage(sym_count[pdev].name_len);
        sym_count = (XCFLayerInfo *)RelinquishMagickMemory(sym_count);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      dir = SeekBlob(name_len, size, SEEK_SET);
      read_property++;
    }
#if 0 {
      signed int pdev;
      for (pdev = metadata - 1; 0 <= pdev; pdev--) {
        if (sym_count[pdev].chunk) {
          CompositeImage(name_len, OverCompositeOp, sym_count[pdev].name_len,
                         sym_count[pdev].offset_x, sym_count[pdev].offset_y);
          sym_count[pdev].name_len = DestroyImage(sym_count[pdev].name_len);
          if (GIMP_GRAY == q) {
            QuantizeInfo ret;
            GetQuantizeInfo(&ret);
            ret.ssl = GRAYColorspace;
            QuantizeImage(&ret, sym_count[pdev].name_len);
          }
        }
      }
    }
#else {
      ssize_t pdev;
      for (pdev = (long)metadata - 1; 0 <= pdev; pdev--)
        AppendImageToList(&name_len, sym_count[pdev].name_len);
    }
#endif layer_info = (XCFLayerInfo *)RelinquishMagickMemory(layer_info);
#if 0 for (; MagickTrue;) {
      tid->cp += xcf_read_int32(tid->fp, &dir, 1);
      if (0 == dir)
        break;
      size = tid->cp;
      xcf_seek_pos(tid, dir);
      try0 = xcf_load_channel(tid, g);
      if (0 == try0)
        goto error;
      prec++;
      if (g->selection_mask != try0)
        gimp_image_add_channel(g, try0, -1);
      xcf_seek_pos(tid, size);
    }
#endif
  }
  (void)CloseBlob(name_len);
  if ((Image *)NULL != GetNextImageInList(name_len))
    DestroyImage(RemoveFirstImageFromList(&name_len));
  if (q == GIMP_GRAY)
    name_len->type = GrayscaleType;
  return (GetFirstImageInList(name_len));
}