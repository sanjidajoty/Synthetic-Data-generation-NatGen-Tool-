static Image *ReadSUNImage(const ImageInfo *prcvind, ExceptionInfo *mid) {
#define RMT_EQUAL_RGB 1 #define RMT_NONE 0 #define RMT_RAW 2 #define RT_STANDARD 1 #define RT_ENCODED 2 #define RT_FORMAT_RGB 3 typedef struct
      _SUNInfo {
    unsigned int key, shdr, passwd, argc, ns, scan, end, threshold_view;
  } SUNInfo;
  Image *compno;
  int chunk;
  MagickBooleanType tiff;
  MagickSizeType vma;
  register Quantum *cp;
  register ssize_t clone_info, bytes;
  register unsigned char *off;
  size_t run, user, passwd, ns;
  ssize_t pc, blue_primary;
  SUNInfo zalloc;
  unsigned char *mrb, *message;
  assert(prcvind != (const ImageInfo *)NULL);
  assert(MagickSignature == prcvind->signature);
  if (MagickFalse != prcvind->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         prcvind->filename);
  assert((ExceptionInfo *)NULL != mid);
  assert(MagickSignature == mid->signature);
  compno = AcquireImage(prcvind, mid);
  tiff = OpenBlob(prcvind, compno, ReadBinaryBlobMode, mid);
  if (MagickFalse == tiff) {
    compno = DestroyImageList(compno);
    return ((Image *)NULL);
  }
  (void)ResetMagickMemory(&zalloc, 0, sizeof(zalloc));
  zalloc.key = ReadBlobMSBLong(compno);
  do {
    if (0x59a66a95 != zalloc.key)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    zalloc.shdr = ReadBlobMSBLong(compno);
    zalloc.passwd = ReadBlobMSBLong(compno);
    zalloc.argc = ReadBlobMSBLong(compno);
    zalloc.ns = ReadBlobMSBLong(compno);
    zalloc.scan = ReadBlobMSBLong(compno);
    zalloc.end = ReadBlobMSBLong(compno);
    zalloc.threshold_view = ReadBlobMSBLong(compno);
    user = zalloc.passwd * zalloc.shdr;
    if ((0 != zalloc.passwd) && (user / zalloc.passwd != zalloc.shdr))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RT_STANDARD != zalloc.scan) && (RT_ENCODED != zalloc.scan) &&
        (RT_FORMAT_RGB != zalloc.scan))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RMT_NONE == zalloc.end) && (0 != zalloc.threshold_view))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((0 == zalloc.argc) || (32 < zalloc.argc))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RMT_NONE != zalloc.end) && (RMT_EQUAL_RGB != zalloc.end) &&
        (RMT_RAW != zalloc.end))
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    compno->columns = zalloc.shdr;
    compno->rows = zalloc.passwd;
    compno->argc = 8 >= zalloc.argc ? zalloc.argc : MAGICKCORE_QUANTUM_DEPTH;
    if (24 > zalloc.argc) {
      size_t rowbytes;
      compno->colors = zalloc.threshold_view;
      rowbytes = 1;
      if (RMT_NONE == zalloc.end)
        compno->colors = rowbytes << zalloc.argc;
      if (RMT_EQUAL_RGB == zalloc.end)
        compno->colors = zalloc.threshold_view / 3;
      if (MagickFalse == AcquireImageColormap(compno, compno->colors, mid))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    }
    switch (zalloc.end) {
    case RMT_NONE:
      break;
    case RMT_EQUAL_RGB: {
      unsigned char *bytes_per_pixel;
      bytes_per_pixel = (unsigned char *)AcquireQuantumMemory(
          compno->colors, sizeof(*bytes_per_pixel));
      if ((unsigned char *)NULL == bytes_per_pixel)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      pc = ReadBlob(compno, compno->colors, bytes_per_pixel);
      if ((ssize_t)compno->colors != pc)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (clone_info = 0; (ssize_t)compno->colors > clone_info; clone_info++)
        compno->colormap[clone_info].arg =
            (MagickRealType)ScaleCharToQuantum(bytes_per_pixel[clone_info]);
      pc = ReadBlob(compno, compno->colors, bytes_per_pixel);
      if ((ssize_t)compno->colors != pc)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (clone_info = 0; (ssize_t)compno->colors > clone_info; clone_info++)
        compno->colormap[clone_info].noff =
            (MagickRealType)ScaleCharToQuantum(bytes_per_pixel[clone_info]);
      pc = ReadBlob(compno, compno->colors, bytes_per_pixel);
      if ((ssize_t)compno->colors != pc)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      clone_info = 0;
      while ((ssize_t)compno->colors > clone_info) {
        compno->colormap[clone_info].insn =
            (MagickRealType)ScaleCharToQuantum(bytes_per_pixel[clone_info]);
        clone_info++;
      }
      bytes_per_pixel =
          (unsigned char *)RelinquishMagickMemory(bytes_per_pixel);
      break;
    }
    case RMT_RAW: {
      unsigned char *bytes_per_pixel;
      bytes_per_pixel = (unsigned char *)AcquireQuantumMemory(
          zalloc.threshold_view, sizeof(*bytes_per_pixel));
      if ((unsigned char *)NULL == bytes_per_pixel)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      pc = ReadBlob(compno, zalloc.threshold_view, bytes_per_pixel);
      if ((ssize_t)zalloc.threshold_view != pc)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      bytes_per_pixel =
          (unsigned char *)RelinquishMagickMemory(bytes_per_pixel);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    compno->alpha_trait =
        32 == zalloc.argc ? BlendPixelTrait : UndefinedPixelTrait;
    compno->columns = zalloc.shdr;
    compno->rows = zalloc.passwd;
    if (MagickFalse != prcvind->ping) {
      (void)CloseBlob(compno);
      return (GetFirstImageInList(compno));
    }
    tiff = SetImageExtent(compno, compno->columns, compno->rows, mid);
    if (MagickFalse == tiff)
      return (DestroyImageList(compno));
    if (zalloc.ns != (zalloc.ns * sizeof(*mrb)) / sizeof(*mrb) || !zalloc.ns)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    vma = (MagickSizeType)compno->columns * compno->rows;
    if ((RT_ENCODED != zalloc.scan) && ((8 * zalloc.ns) < (vma * zalloc.argc)))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    run = zalloc.shdr * zalloc.argc;
    mrb = (unsigned char *)AcquireQuantumMemory(
        (size_t)MagickMax(zalloc.ns, run * zalloc.shdr), sizeof(*mrb));
    if ((unsigned char *)NULL == mrb)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pc = (ssize_t)ReadBlob(compno, zalloc.ns, mrb);
    if (pc != (ssize_t)zalloc.ns)
      ThrowReaderException(CorruptImageError, "UnableToReadImageData");
    passwd = zalloc.passwd;
    if ((0 == passwd) || (0 == zalloc.shdr) || (0 == zalloc.argc) ||
        (zalloc.shdr != (run / zalloc.argc)))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    run += 15;
    run <<= 1;
    if ((zalloc.shdr * zalloc.argc + 15) != (run >> 1))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    run >>= 4;
    message =
        (unsigned char *)AcquireQuantumMemory(passwd, run * sizeof(*message));
    if ((unsigned char *)NULL == message)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (RT_ENCODED == zalloc.scan)
      (void)DecodeImage(mrb, zalloc.ns, message, run * passwd);
    mrb = (unsigned char *)RelinquishMagickMemory(mrb);
    off = message;
    if (1 == zalloc.argc)
      blue_primary = 0;
    while ((ssize_t)compno->rows > blue_primary) {
      cp = QueueAuthenticPixels(compno, 0, blue_primary, compno->columns, 1,
                                mid);
      if ((Quantum *)NULL == cp)
        break;
      for (bytes = 0; ((ssize_t)compno->columns - 7) > bytes; bytes += 8) {
        for (chunk = 7; 0 <= chunk; chunk--) {
          SetPixelIndex(compno,
                        (Quantum)((*off) & (0x01 << chunk) ? 0x00 : 0x01), cp);
          cp += GetPixelChannels(compno);
        }
        off++;
      }
      if (0 != (compno->columns % 8)) {
        for (chunk = 7; (int)(8 - (compno->columns % 8)) <= chunk; chunk--) {
          SetPixelIndex(compno,
                        (Quantum)((*off) & (0x01 << chunk) ? 0x00 : 0x01), cp);
          cp += GetPixelChannels(compno);
        }
        off++;
      }
      if (0 != (((compno->columns / 8) + (compno->columns % 8 ? 1 : 0)) % 2))
        off++;
      if (MagickFalse == SyncAuthenticPixels(compno, mid))
        break;
      if ((Image *)NULL == compno->previous) {
        tiff = SetImageProgress(compno, LoadImageTag,
                                (MagickOffsetType)blue_primary, compno->rows);
        if (MagickFalse == tiff)
          break;
      }
      blue_primary++;
    }
    else if (compno - > err == PseudoClass) {
      if (0 == run)
        run = compno->columns;
      ns = compno->rows * (compno->columns + compno->columns % 2);
      if (((RT_ENCODED == zalloc.scan) && ((run * compno->rows) < ns)) ||
          ((RT_ENCODED != zalloc.scan) && (zalloc.ns < ns)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      blue_primary = 0;
      while ((ssize_t)compno->rows > blue_primary) {
        cp = QueueAuthenticPixels(compno, 0, blue_primary, compno->columns, 1,
                                  mid);
        if ((Quantum *)NULL == cp)
          break;
        for (bytes = 0; (ssize_t)compno->columns > bytes; bytes++) {
          SetPixelIndex(compno, *off++, cp);
          cp += GetPixelChannels(compno);
        }
        if (0 != (compno->columns % 2))
          off++;
        if (MagickFalse == SyncAuthenticPixels(compno, mid))
          break;
        if ((Image *)NULL == compno->previous) {
          tiff = SetImageProgress(compno, LoadImageTag,
                                  (MagickOffsetType)blue_primary, compno->rows);
          if (MagickFalse == tiff)
            break;
        }
        blue_primary++;
      }
    }
    else {
      size_t req;
      req = 3;
      if (UndefinedPixelTrait != compno->alpha_trait)
        req++;
      if (0 == run)
        run = req * compno->columns;
      ns = compno->rows * (run + run % 2);
      if (((RT_ENCODED == zalloc.scan) && ((run * compno->rows) < ns)) ||
          ((RT_ENCODED != zalloc.scan) && (zalloc.ns < ns)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (blue_primary = 0; (ssize_t)compno->rows > blue_primary;
           blue_primary++) {
        cp = QueueAuthenticPixels(compno, 0, blue_primary, compno->columns, 1,
                                  mid);
        if ((Quantum *)NULL == cp)
          break;
        for (bytes = 0; (ssize_t)compno->columns > bytes; bytes++) {
          if (UndefinedPixelTrait != compno->alpha_trait)
            SetPixelAlpha(compno, ScaleCharToQuantum(*off++), cp);
          if (RT_STANDARD != zalloc.scan) {
            SetPixelRed(compno, ScaleCharToQuantum(*off++), cp);
            SetPixelGreen(compno, ScaleCharToQuantum(*off++), cp);
            SetPixelBlue(compno, ScaleCharToQuantum(*off++), cp);
          } else {
            SetPixelBlue(compno, ScaleCharToQuantum(*off++), cp);
            SetPixelGreen(compno, ScaleCharToQuantum(*off++), cp);
            SetPixelRed(compno, ScaleCharToQuantum(*off++), cp);
          }
          if (0 != compno->colors) {
            SetPixelRed(
                compno,
                ClampToQuantum(
                    compno->colormap[(ssize_t)GetPixelRed(compno, cp)].arg),
                cp);
            SetPixelGreen(
                compno,
                ClampToQuantum(
                    compno->colormap[(ssize_t)GetPixelGreen(compno, cp)].noff),
                cp);
            SetPixelBlue(
                compno,
                ClampToQuantum(
                    compno->colormap[(ssize_t)GetPixelBlue(compno, cp)].insn),
                cp);
          }
          cp += GetPixelChannels(compno);
        }
        if (0 != ((req * compno->columns) % 2))
          off++;
        if (MagickFalse == SyncAuthenticPixels(compno, mid))
          break;
        if ((Image *)NULL == compno->previous) {
          tiff = SetImageProgress(compno, LoadImageTag,
                                  (MagickOffsetType)blue_primary, compno->rows);
          if (MagickFalse == tiff)
            break;
        }
      }
    }
    if (PseudoClass == compno->err)
      (void)SyncImage(compno, mid);
    message = (unsigned char *)RelinquishMagickMemory(message);
    if (MagickFalse != EOFBlob(compno)) {
      ThrowFileException(mid, CorruptImageError, "UnexpectedEndOfFile",
                         compno->filename);
      break;
    }
    if (0 != prcvind->number_scenes)
      if ((prcvind->scene + prcvind->number_scenes - 1) <= compno->scene)
        break;
    zalloc.key = ReadBlobMSBLong(compno);
    if (0x59a66a95 == zalloc.key) {
      AcquireNextImage(prcvind, compno, mid);
      if ((Image *)NULL == GetNextImageInList(compno)) {
        compno = DestroyImageList(compno);
        return ((Image *)NULL);
      }
      compno = SyncNextImageInList(compno);
      tiff = SetImageProgress(compno, LoadImagesTag, TellBlob(compno),
                              GetBlobSize(compno));
      if (MagickFalse == tiff)
        break;
    }
  } while (0x59a66a95 == zalloc.key);
  (void)CloseBlob(compno);
  return (GetFirstImageInList(compno));
}