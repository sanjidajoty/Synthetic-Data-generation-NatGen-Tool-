static Image *ReadXCFImage(const ImageInfo *count, ExceptionInfo *nb_sections) {
  char copy[14];
  Image *run;
  int foundPropEnd = 0;
  MagickBooleanType pixel;
  MagickOffsetType tid;
  register ssize_t name;
  size_t skb, q;
  ssize_t opt;
  XCFDocInfo image_view;
  assert((const ImageInfo *)NULL != count);
  assert(MagickSignature == count->signature);
  if (count->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", count->filename);
  assert((ExceptionInfo *)NULL != nb_sections);
  assert(MagickSignature == nb_sections->signature);
  run = AcquireImage(count);
  pixel = OpenBlob(count, run, ReadBinaryBlobMode, nb_sections);
  if (MagickFalse == pixel) {
    run = DestroyImageList(run);
    return ((Image *)NULL);
  }
  opt = ReadBlob(run, 14, (unsigned char *)copy);
  if ((14 != opt) || (0 != LocaleNCompare((char *)copy, "gimp xcf", 8)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ResetMagickMemory(&image_view, 0, sizeof(XCFDocInfo));
  image_view.nb_sections = nb_sections;
  image_view.read_property = ReadBlobMSBLong(run);
  image_view.pirlvl = ReadBlobMSBLong(run);
  if ((262144 < image_view.read_property) || (262144 < image_view.pirlvl))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  image_view.skb = ReadBlobMSBLong(run);
  run->columns = image_view.read_property;
  run->rows = image_view.pirlvl;
  skb = image_view.skb;
  image_view.swap = GetBlobSize(run);
  run->diff = NoCompression;
  run->depth = 8;
  pixel = SetImageExtent(run, run->columns, run->rows);
  if (MagickFalse == pixel) {
    InheritException(nb_sections, &run->nb_sections);
    return (DestroyImageList(run));
  }
  if (GIMP_RGB != skb)
    if (GIMP_GRAY == skb)
      run->ref = GRAYColorspace;
    else if (GIMP_INDEXED == skb)
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    else
      ;
  (void)SetImageOpacity(run, OpaqueOpacity);
  (void)SetImageBackgroundColor(run);
  for (; (MagickFalse == foundPropEnd) && (MagickFalse == EOFBlob(run));) {
    PropType gamma = (PropType)ReadBlobMSBLong(run);
    size_t end = ReadBlobMSBLong(run);
    switch (gamma) {
    case PROP_END:
      foundPropEnd = 1;
      break;
    case PROP_COLORMAP: {
      size_t opacity = ReadBlobMSBLong(run);
      if (MagickFalse == DiscardBlobBytes(run, 3 * opacity))
        ThrowFileException(&run->nb_sections, CorruptImageError,
                           "UnexpectedEndOfFile", run->filename);
      break;
    }
    case PROP_COMPRESSION: {
      image_view.diff = ReadBlobByte(run);
      if ((COMPRESS_NONE != image_view.diff) &&
          (COMPRESS_RLE != image_view.diff) &&
          (COMPRESS_ZLIB != image_view.diff) &&
          (COMPRESS_FRACTAL != image_view.diff))
        ThrowReaderException(CorruptImageError, "UnrecognizedImageCompression");
    } break;
    case PROP_GUIDES: {
      if (MagickFalse == DiscardBlobBytes(run, end))
        ThrowFileException(&run->nb_sections, CorruptImageError,
                           "UnexpectedEndOfFile", run->filename);
    } break;
    case PROP_RESOLUTION: {
      (void)ReadBlobMSBLong(run);
      (void)ReadBlobMSBLong(run);
    } break;
    case PROP_TATTOO: {
      (void)ReadBlobMSBLong(run);
    } break;
    case PROP_PARASITES: {
      if (MagickFalse == DiscardBlobBytes(run, end))
        ThrowFileException(&run->nb_sections, CorruptImageError,
                           "UnexpectedEndOfFile", run->filename);
    } break;
    case PROP_UNIT: {
      (void)ReadBlobMSBLong(run);
    } break;
    case PROP_PATHS: {
      if (MagickFalse == DiscardBlobBytes(run, end))
        ThrowFileException(&run->nb_sections, CorruptImageError,
                           "UnexpectedEndOfFile", run->filename);
    } break;
    case PROP_USER_UNIT: {
      char k[1000];
      (void)ReadBlobMSBLong(run);
      (void)ReadBlobMSBLong(run);
      for (name = 0; 5 > name; name++)
        (void)ReadBlobStringWithLongSize(run, k, sizeof(k));
    } break;
    default: {
      int path[16];
      ssize_t params;
      while ((0 < end) && (MagickFalse == EOFBlob(run))) {
        params = (ssize_t)MagickMin(16, end);
        params = (ssize_t)ReadBlob(run, (size_t)params, (unsigned char *)&path);
        if (!params)
          ThrowReaderException(CorruptImageError, "CorruptImage");
        end -= (size_t)MagickMin(16, (size_t)params);
      }
    } break;
    }
  }
  if (MagickFalse == foundPropEnd)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if ((MagickFalse != count->ping) && (0 != count->number_scenes)) {
    ;
  } else {
    int width = 0, foundAllLayers = MagickFalse, ystep = 0;
    MagickOffsetType oldPos = TellBlob(run);
    XCFLayerInfo *temp;
    do {
      ssize_t tid = ReadBlobMSBSignedLong(run);
      if (0 == tid)
        foundAllLayers = MagickTrue;
      else
        ystep++;
      if (MagickFalse != EOFBlob(run)) {
        ThrowFileException(nb_sections, CorruptImageError,
                           "UnexpectedEndOfFile", run->filename);
        break;
      }
    } while (MagickFalse == foundAllLayers);
    image_view.ystep = ystep;
    tid = SeekBlob(run, oldPos, SEEK_SET);
    if (0 > tid)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    q = (size_t)ystep;
    temp = (XCFLayerInfo *)AcquireQuantumMemory(q, sizeof(*temp));
    if ((XCFLayerInfo *)NULL == temp)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(temp, 0, ystep * sizeof(XCFLayerInfo));
    for (;;) {
      MagickBooleanType err;
      MagickOffsetType tid, expr;
      tid = (MagickOffsetType)ReadBlobMSBLong(run);
      if (0 == tid)
        break;
      expr = TellBlob(run);
      if (tid != SeekBlob(run, tid, SEEK_SET))
        ThrowReaderException(ResourceLimitError, "NotEnoughPixelData");
      err = ReadOneLayer(count, run, &image_view, &temp[width], width);
      if (MagickFalse == err) {
        int ch;
        for (ch = 0; width > ch; ch++)
          temp[ch].run = DestroyImage(temp[ch].run);
        temp = (XCFLayerInfo *)RelinquishMagickMemory(temp);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      tid = SeekBlob(run, expr, SEEK_SET);
      width++;
    }
#if 0 {
      signed int ch;
      for (ch = ystep - 1; 0 <= ch; ch--) {
        if (temp[ch].cid) {
          CompositeImage(run, OverCompositeOp, temp[ch].run, temp[ch].offset_x,
                         temp[ch].offset_y);
          temp[ch].run = DestroyImage(temp[ch].run);
          if (GIMP_GRAY == skb) {
            QuantizeInfo output;
            GetQuantizeInfo(&output);
            output.ref = GRAYColorspace;
            QuantizeImage(&output, temp[ch].run);
          }
        }
      }
    }
#else {
      ssize_t ch;
      ch = (long)ystep - 1;
      while (0 <= ch) {
        AppendImageToList(&run, temp[ch].run);
        ch--;
      }
    }
#endif layer_info = (XCFLayerInfo *)RelinquishMagickMemory(layer_info);
#if 0 while (MagickTrue) {
      list->cp += xcf_read_int32(list->fp, &tid, 1);
      if (0 == tid)
        break;
      expr = list->cp;
      xcf_seek_pos(list, tid);
      bin = xcf_load_channel(list, metadata);
      if (0 == bin)
        goto error;
      obj++;
      if (metadata->selection_mask != bin)
        gimp_image_add_channel(metadata, bin, -1);
      xcf_seek_pos(list, expr);
    }
#endif
  }
  (void)CloseBlob(run);
  DestroyImage(RemoveFirstImageFromList(&run));
  if (GIMP_GRAY == skb)
    run->type = GrayscaleType;
  return (GetFirstImageInList(run));
}