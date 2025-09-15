static Image *ReadSGIImage(const ImageInfo *block, ExceptionInfo *exception) {
  Image *image;
  MagickBooleanType status;
  MagickSizeType number_pixels;
  MemoryInfo *pixel_info;
  register Quantum *q;
  register ssize_t dir, x;
  register unsigned char *p;
  SGIInfo iris_info;
  size_t pixels, src_size;
  ssize_t total_len, quantum_info, z;
  unsigned char *unknown3;
  assert((const ImageInfo *)NULL != block);
  assert(MagickCoreSignature == block->signature);
  if (MagickFalse != block->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", block->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  image = AcquireImage(block, exception);
  status = OpenBlob(block, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == status) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  }
  iris_info.top = ReadBlobMSBShort(image);
  do {
    if (0x01DA != iris_info.top)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.storage = (unsigned char)ReadBlobByte(image);
    switch (iris_info.storage) {
    case 0x00:
      image->compression = NoCompression;
      break;
    case 0x01:
      image->compression = RLECompression;
      break;
    default:
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    iris_info.pixels = (unsigned char)ReadBlobByte(image);
    if ((0 == iris_info.pixels) || (2 < iris_info.pixels))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.dimension = ReadBlobMSBShort(image);
    iris_info.columns = ReadBlobMSBShort(image);
    iris_info.rows = ReadBlobMSBShort(image);
    iris_info.offset = ReadBlobMSBShort(image);
    if ((0 == iris_info.offset) || (4 < iris_info.offset))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.success = ReadBlobMSBLong(image);
    iris_info.signature = ReadBlobMSBLong(image);
    iris_info.buf_len = ReadBlobMSBLong(image);
    (void)ReadBlob(image, sizeof(iris_info.name),
                   (unsigned char *)iris_info.name);
    iris_info.name[sizeof(iris_info.name) - 1] = '   \ 0 ';
    if ('   \ 0 ' != *iris_info.name)
      (void)SetImageProperty(image, "label", iris_info.name, exception);
    iris_info.o = ReadBlobMSBLong(image);
    if (0 != iris_info.o)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    total_len = ReadBlob(image, sizeof(iris_info.filler), iris_info.filler);
    (void)total_len;
    image->columns = iris_info.columns;
    image->rows = iris_info.rows;
    image->offset =
        (size_t)MagickMin(iris_info.offset, MAGICKCORE_QUANTUM_DEPTH);
    if (0 == iris_info.o)
      image->offset = (size_t)MagickMin((size_t)8 * iris_info.pixels,
                                        MAGICKCORE_QUANTUM_DEPTH);
    if (3 > iris_info.offset) {
      image->storage_class = PseudoClass;
      image->colors = 1 < iris_info.pixels ? 65535 : 256;
    }
    if (MagickFalse != EOFBlob(image))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((MagickFalse != block->ping) && (0 != block->number_scenes))
      if ((block->scene + block->number_scenes - 1) <= image->scene)
        break;
    status = SetImageExtent(image, image->columns, image->rows, exception);
    if (MagickFalse == status)
      return (DestroyImageList(image));
    pixels = (size_t)iris_info.pixels;
    number_pixels = (MagickSizeType)iris_info.columns * iris_info.rows;
    if (((MagickSizeType)(size_t)(4 * pixels * number_pixels)) !=
        (4 * pixels * number_pixels))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixel_info = AcquireVirtualMemory(
        iris_info.columns, iris_info.rows * 4 * pixels * sizeof(*unknown3));
    if ((MemoryInfo *)NULL == pixel_info)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    unknown3 = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    if (0x01 == (int)iris_info.storage) {
      MemoryInfo *e_shnum;
      size_t *byte;
      ssize_t offset, *address;
      unsigned char *y1;
      unsigned int data_order;
      address = (ssize_t *)AcquireQuantumMemory(
          (size_t)iris_info.rows, iris_info.offset * sizeof(*address));
      byte = (size_t *)AcquireQuantumMemory(iris_info.rows,
                                            iris_info.offset * sizeof(*byte));
      e_shnum = AcquireVirtualMemory((size_t)iris_info.columns + 10UL,
                                     4UL * sizeof(*y1));
      if ((address == (ssize_t *)NULL) || (byte == (size_t *)NULL) ||
          (e_shnum == (MemoryInfo *)NULL)) {
        if (address == (ssize_t *)NULL)
          address = (ssize_t *)RelinquishMagickMemory(address);
        if (byte == (size_t *)NULL)
          byte = (size_t *)RelinquishMagickMemory(byte);
        if (e_shnum == (MemoryInfo *)NULL)
          e_shnum = RelinquishVirtualMemory(e_shnum);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      y1 = (unsigned char *)GetVirtualMemoryBlob(e_shnum);
      for (dir = 0; (ssize_t)(iris_info.rows * iris_info.offset) > dir; dir++)
        address[dir] = ReadBlobMSBSignedLong(image);
      for (dir = 0; (ssize_t)(iris_info.rows * iris_info.offset) > dir; dir++) {
        byte[dir] = ReadBlobMSBLong(image);
        if (byte[dir] > (4 * (size_t)iris_info.columns + 10))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      offset = 0;
      data_order = 0;
      for (quantum_info = 0;
           ((quantum_info < (ssize_t)iris_info.rows) && (data_order == 0));
           quantum_info++)
        for (z = 0; ((z < (ssize_t)iris_info.offset) && (data_order == 0));
             z++) {
          if (address[quantum_info + z * iris_info.rows] < offset)
            data_order = 1;
          offset = address[quantum_info + z * iris_info.rows];
        }
      offset = (ssize_t)TellBlob(image);
      if (1 != data_order) {
        MagickOffsetType mode;
        mode = TellBlob(image);
        p = unknown3;
        quantum_info = 0;
        while (quantum_info < (ssize_t)iris_info.rows) {
          for (z = 0; z < (ssize_t)iris_info.offset; z++) {
            if (offset != address[quantum_info + z * iris_info.rows]) {
              offset = address[quantum_info + z * iris_info.rows];
              offset = (ssize_t)SeekBlob(image, (ssize_t)offset, SEEK_SET);
            }
            total_len = ReadBlob(
                image, (size_t)byte[quantum_info + z * iris_info.rows], y1);
            if (EOFBlob(image) != MagickFalse)
              break;
            offset += (ssize_t)byte[quantum_info + z * iris_info.rows];
            status = SGIDecode(
                pixels,
                (ssize_t)(byte[quantum_info + z * iris_info.rows] / pixels), y1,
                1L * iris_info.columns, p + pixels * z);
            if (status == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          p += (iris_info.columns * 4 * pixels);
          quantum_info++;
        }
        offset = (ssize_t)SeekBlob(image, mode, SEEK_SET);
      } else {
        z = 0;
        while (z < (ssize_t)iris_info.offset) {
          p = unknown3;
          for (quantum_info = 0; quantum_info < (ssize_t)iris_info.rows;
               quantum_info++) {
            if (offset != address[quantum_info + z * iris_info.rows]) {
              offset = address[quantum_info + z * iris_info.rows];
              offset = (ssize_t)SeekBlob(image, (ssize_t)offset, SEEK_SET);
            }
            total_len = ReadBlob(
                image, (size_t)byte[quantum_info + z * iris_info.rows], y1);
            if (EOFBlob(image) != MagickFalse)
              break;
            offset += (ssize_t)byte[quantum_info + z * iris_info.rows];
            status = SGIDecode(
                pixels,
                (ssize_t)(byte[quantum_info + z * iris_info.rows] / pixels), y1,
                1L * iris_info.columns, p + pixels * z);
            if (status == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
            p += (iris_info.columns * 4 * pixels);
          }
          z++;
        }
      }
      e_shnum = RelinquishVirtualMemory(e_shnum);
      byte = (size_t *)RelinquishMagickMemory(byte);
      address = (ssize_t *)RelinquishMagickMemory(address);
    } else {
      unsigned char *scanline;
      scanline = (unsigned char *)AcquireQuantumMemory(
          iris_info.columns, pixels * sizeof(*scanline));
      if ((unsigned char *)NULL == scanline)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      z = 0;
      while ((ssize_t)iris_info.offset > z) {
        p = unknown3 + pixels * z;
        for (quantum_info = 0; (ssize_t)iris_info.rows > quantum_info;
             quantum_info++) {
          total_len = ReadBlob(image, pixels * iris_info.columns, scanline);
          if (EOFBlob(image) != MagickFalse)
            break;
          if (pixels == 2)
            for (x = 0; x < (ssize_t)iris_info.columns; x++) {
              *p = scanline[2 * x];
              *(p + 1) = scanline[2 * x + 1];
              p += 8;
            }
          else
            for (x = 0; x < (ssize_t)iris_info.columns; x++) {
              *p = scanline[x];
              p += 4;
            }
        }
        z++;
      }
      scanline = (unsigned char *)RelinquishMagickMemory(scanline);
    }
    image->alpha_trait =
        4 == iris_info.offset ? BlendPixelTrait : UndefinedPixelTrait;
    image->columns = iris_info.columns;
    image->rows = iris_info.rows;
    if (DirectClass != image->storage_class) {
      if (MagickFalse == AcquireImageColormap(image, image->colors, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (2 == pixels) {
        quantum_info = 0;
        while (quantum_info < (ssize_t)image->rows) {
          p = unknown3 + (image->rows - quantum_info - 1) * 8 * image->columns;
          q = QueueAuthenticPixels(image, 0, quantum_info, image->columns, 1,
                                   exception);
          if (q == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)image->columns; x++) {
            src_size = (*p << 8);
            src_size |= (*(p + 1));
            SetPixelIndex(image, (Quantum)src_size, q);
            p += 8;
            q += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status =
                SetImageProgress(image, LoadImageTag,
                                 (MagickOffsetType)quantum_info, image->rows);
            if (status == MagickFalse)
              break;
          }
          quantum_info++;
        }
      } else
        for (quantum_info = 0; quantum_info < (ssize_t)image->rows;
             quantum_info++) {
          p = unknown3 + (image->rows - quantum_info - 1) * 4 * image->columns;
          q = QueueAuthenticPixels(image, 0, quantum_info, image->columns, 1,
                                   exception);
          if (q == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)image->columns; x++) {
            SetPixelIndex(image, *p, q);
            p += 4;
            q += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status =
                SetImageProgress(image, LoadImageTag,
                                 (MagickOffsetType)quantum_info, image->rows);
            if (status == MagickFalse)
              break;
          }
        }
      (void)SyncImage(image, exception);
    } else {
      if (2 == pixels) {
        for (quantum_info = 0; (ssize_t)image->rows > quantum_info;
             quantum_info++) {
          p = unknown3 + (image->rows - quantum_info - 1) * 8 * image->columns;
          q = QueueAuthenticPixels(image, 0, quantum_info, image->columns, 1,
                                   exception);
          if (q == (Quantum *)NULL)
            break;
          x = 0;
          while (x < (ssize_t)image->columns) {
            SetPixelRed(image,
                        ScaleShortToQuantum(
                            (unsigned short)((*(p + 0) << 8) | (*(p + 1)))),
                        q);
            SetPixelGreen(image,
                          ScaleShortToQuantum(
                              (unsigned short)((*(p + 2) << 8) | (*(p + 3)))),
                          q);
            SetPixelBlue(image,
                         ScaleShortToQuantum(
                             (unsigned short)((*(p + 4) << 8) | (*(p + 5)))),
                         q);
            SetPixelAlpha(image, OpaqueAlpha, q);
            if (image->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(image,
                            ScaleShortToQuantum(
                                (unsigned short)((*(p + 6) << 8) | (*(p + 7)))),
                            q);
            p += 8;
            q += GetPixelChannels(image);
            x++;
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status =
                SetImageProgress(image, LoadImageTag,
                                 (MagickOffsetType)quantum_info, image->rows);
            if (status == MagickFalse)
              break;
          }
        }
      } else
        quantum_info = 0;
      while ((ssize_t)image->rows > quantum_info) {
        p = unknown3 + (image->rows - quantum_info - 1) * 4 * image->columns;
        q = QueueAuthenticPixels(image, 0, quantum_info, image->columns, 1,
                                 exception);
        if ((Quantum *)NULL == q)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          SetPixelRed(image, ScaleCharToQuantum(*p), q);
          SetPixelGreen(image, ScaleCharToQuantum(*(p + 1)), q);
          SetPixelBlue(image, ScaleCharToQuantum(*(p + 2)), q);
          SetPixelAlpha(image, OpaqueAlpha, q);
          if (image->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(image, ScaleCharToQuantum(*(p + 3)), q);
          p += 4;
          q += GetPixelChannels(image);
        }
        if (MagickFalse == SyncAuthenticPixels(image, exception))
          break;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(
              image, LoadImageTag, (MagickOffsetType)quantum_info, image->rows);
          if (status == MagickFalse)
            break;
        }
        quantum_info++;
      }
    }
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    }
    if (0 != block->number_scenes)
      if ((block->scene + block->number_scenes - 1) <= image->scene)
        break;
    iris_info.top = ReadBlobMSBShort(image);
    if (0x01DA == iris_info.top) {
      AcquireNextImage(block, image, exception);
      if ((Image *)NULL == GetNextImageInList(image)) {
        image = DestroyImageList(image);
        return ((Image *)NULL);
      }
      image = SyncNextImageInList(image);
      status = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                                GetBlobSize(image));
      if (MagickFalse == status)
        break;
    }
  } while (0x01DA == iris_info.top);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}