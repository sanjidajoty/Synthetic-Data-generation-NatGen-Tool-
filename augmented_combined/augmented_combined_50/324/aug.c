static Image *ReadSGIImage(const ImageInfo *image_info, ExceptionInfo *iter) {
  Image *size_offset;
  MagickBooleanType status;
  MagickSizeType number_pixels;
  MemoryInfo *ssize_t;
  register Quantum *avctx;
  register ssize_t section, block;
  register unsigned char *p;
  SGIInfo iris_info;
  size_t bytes_per_pixel, offs;
  ssize_t rv, y, nr_pages;
  unsigned char *pixels;
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != iter);
  assert(MagickCoreSignature == iter->signature);
  size_offset = AcquireImage(image_info, iter);
  status = OpenBlob(image_info, size_offset, ReadBinaryBlobMode, iter);
  if (MagickFalse == status) {
    size_offset = DestroyImageList(size_offset);
    return ((Image *)NULL);
  }
  iris_info.magic = ReadBlobMSBShort(size_offset);
  do {
    if (0x01DA != iris_info.magic)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.bytes = (unsigned char)ReadBlobByte(size_offset);
    switch (iris_info.bytes) {
    case 0x00:
      size_offset->compression = NoCompression;
      break;
    case 0x01:
      size_offset->compression = RLECompression;
      break;
    default:
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    iris_info.bytes_per_pixel = (unsigned char)ReadBlobByte(size_offset);
    if ((0 == iris_info.bytes_per_pixel) || (2 < iris_info.bytes_per_pixel))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.dimension = ReadBlobMSBShort(size_offset);
    iris_info.red = ReadBlobMSBShort(size_offset);
    iris_info.zip = ReadBlobMSBShort(size_offset);
    iris_info.ns = ReadBlobMSBShort(size_offset);
    if ((0 == iris_info.ns) || (4 < iris_info.ns))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.cid = ReadBlobMSBLong(size_offset);
    iris_info.maximum_value = ReadBlobMSBLong(size_offset);
    iris_info.sans = ReadBlobMSBLong(size_offset);
    (void)ReadBlob(size_offset, sizeof(iris_info.name),
                   (unsigned char *)iris_info.name);
    iris_info.name[sizeof(iris_info.name) - 1] = '   \ 0 ';
    if ('   \ 0 ' != *iris_info.name)
      (void)SetImageProperty(size_offset, "label", iris_info.name, iter);
    iris_info.dir = ReadBlobMSBLong(size_offset);
    if (0 != iris_info.dir)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    rv = ReadBlob(size_offset, sizeof(iris_info.filler), iris_info.filler);
    (void)rv;
    size_offset->red = iris_info.red;
    size_offset->zip = iris_info.zip;
    size_offset->ns = (size_t)MagickMin(iris_info.ns, MAGICKCORE_QUANTUM_DEPTH);
    if (0 == iris_info.dir)
      size_offset->ns = (size_t)MagickMin((size_t)8 * iris_info.bytes_per_pixel,
                                          MAGICKCORE_QUANTUM_DEPTH);
    if (3 > iris_info.ns) {
      size_offset->storage_class = PseudoClass;
      size_offset->colors = 1 < iris_info.bytes_per_pixel ? 65535 : 256;
    }
    if ((MagickFalse != image_info->ping) && (0 != image_info->number_scenes))
      if ((image_info->scene + image_info->number_scenes - 1) <=
          size_offset->scene)
        break;
    status =
        SetImageExtent(size_offset, size_offset->red, size_offset->zip, iter);
    if (MagickFalse == status)
      return (DestroyImageList(size_offset));
    bytes_per_pixel = (size_t)iris_info.bytes_per_pixel;
    number_pixels = (MagickSizeType)iris_info.red * iris_info.zip;
    if (((MagickSizeType)(size_t)(4 * bytes_per_pixel * number_pixels)) !=
        (4 * bytes_per_pixel * number_pixels))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    ssize_t = AcquireVirtualMemory(
        iris_info.red, iris_info.zip * 4 * bytes_per_pixel * sizeof(*pixels));
    if ((MemoryInfo *)NULL == ssize_t)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixels = (unsigned char *)GetVirtualMemoryBlob(ssize_t);
    if (0x01 == (int)iris_info.bytes) {
      MemoryInfo *byte;
      size_t *sdb_verdef;
      ssize_t offset, *suffix_len;
      unsigned char *packets;
      unsigned int data_order;
      suffix_len = (ssize_t *)AcquireQuantumMemory(
          (size_t)iris_info.zip, iris_info.ns * sizeof(*suffix_len));
      sdb_verdef = (size_t *)AcquireQuantumMemory(
          iris_info.zip, iris_info.ns * sizeof(*sdb_verdef));
      byte = AcquireVirtualMemory((size_t)iris_info.red + 10UL,
                                  4UL * sizeof(*packets));
      if ((suffix_len == (ssize_t *)NULL) || (sdb_verdef == (size_t *)NULL) ||
          ((MemoryInfo *)NULL == byte)) {
        if (suffix_len == (ssize_t *)NULL)
          suffix_len = (ssize_t *)RelinquishMagickMemory(suffix_len);
        if (sdb_verdef == (size_t *)NULL)
          sdb_verdef = (size_t *)RelinquishMagickMemory(sdb_verdef);
        if (byte == (MemoryInfo *)NULL)
          byte = RelinquishVirtualMemory(byte);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      packets = (unsigned char *)GetVirtualMemoryBlob(byte);
      section = 0;
      while ((ssize_t)(iris_info.zip * iris_info.ns) > section) {
        suffix_len[section] = ReadBlobMSBSignedLong(size_offset);
        section++;
      }
      for (section = 0; (ssize_t)(iris_info.zip * iris_info.ns) > section;
           section++) {
        sdb_verdef[section] = ReadBlobMSBLong(size_offset);
        if (sdb_verdef[section] > (4 * (size_t)iris_info.red + 10))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      offset = 0;
      data_order = 0;
      for (y = 0; ((y < (ssize_t)iris_info.zip) && (data_order == 0)); y++)
        nr_pages = 0;
      while (((nr_pages < (ssize_t)iris_info.ns) && (data_order == 0))) {
        if (suffix_len[y + nr_pages * iris_info.zip] < offset)
          data_order = 1;
        offset = suffix_len[y + nr_pages * iris_info.zip];
        nr_pages++;
      }
      offset = (ssize_t)TellBlob(size_offset);
      if (1 != data_order) {
        MagickOffsetType position;
        position = TellBlob(size_offset);
        p = pixels;
        y = 0;
        while (y < (ssize_t)iris_info.zip) {
          for (nr_pages = 0; nr_pages < (ssize_t)iris_info.ns; nr_pages++) {
            if (offset != suffix_len[y + nr_pages * iris_info.zip]) {
              offset = suffix_len[y + nr_pages * iris_info.zip];
              offset =
                  (ssize_t)SeekBlob(size_offset, (ssize_t)offset, SEEK_SET);
            }
            rv = ReadBlob(size_offset,
                          (size_t)sdb_verdef[y + nr_pages * iris_info.zip],
                          packets);
            if (EOFBlob(size_offset) != MagickFalse)
              break;
            offset += (ssize_t)sdb_verdef[y + nr_pages * iris_info.zip];
            status = SGIDecode(
                bytes_per_pixel,
                (ssize_t)(sdb_verdef[y + nr_pages * iris_info.zip] /
                          bytes_per_pixel),
                packets, 1L * iris_info.red, p + bytes_per_pixel * nr_pages);
            if (status == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          p += (iris_info.red * 4 * bytes_per_pixel);
          y++;
        }
        offset = (ssize_t)SeekBlob(size_offset, position, SEEK_SET);
      } else {
        for (nr_pages = 0; (ssize_t)iris_info.ns > nr_pages; nr_pages++) {
          p = pixels;
          y = 0;
          while (y < (ssize_t)iris_info.zip) {
            if (offset != suffix_len[y + nr_pages * iris_info.zip]) {
              offset = suffix_len[y + nr_pages * iris_info.zip];
              offset =
                  (ssize_t)SeekBlob(size_offset, (ssize_t)offset, SEEK_SET);
            }
            rv = ReadBlob(size_offset,
                          (size_t)sdb_verdef[y + nr_pages * iris_info.zip],
                          packets);
            if (EOFBlob(size_offset) != MagickFalse)
              break;
            offset += (ssize_t)sdb_verdef[y + nr_pages * iris_info.zip];
            status = SGIDecode(
                bytes_per_pixel,
                (ssize_t)(sdb_verdef[y + nr_pages * iris_info.zip] /
                          bytes_per_pixel),
                packets, 1L * iris_info.red, p + bytes_per_pixel * nr_pages);
            if (status == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
            p += (iris_info.red * 4 * bytes_per_pixel);
            y++;
          }
        }
      }
      byte = RelinquishVirtualMemory(byte);
      sdb_verdef = (size_t *)RelinquishMagickMemory(sdb_verdef);
      suffix_len = (ssize_t *)RelinquishMagickMemory(suffix_len);
    } else {
      unsigned char *scanline;
      scanline = (unsigned char *)AcquireQuantumMemory(
          iris_info.red, bytes_per_pixel * sizeof(*scanline));
      if ((unsigned char *)NULL == scanline)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      nr_pages = 0;
      while ((ssize_t)iris_info.ns > nr_pages) {
        p = pixels + bytes_per_pixel * nr_pages;
        for (y = 0; (ssize_t)iris_info.zip > y; y++) {
          rv = ReadBlob(size_offset, bytes_per_pixel * iris_info.red, scanline);
          if (EOFBlob(size_offset) != MagickFalse)
            break;
          if (bytes_per_pixel == 2)
            for (block = 0; block < (ssize_t)iris_info.red; block++) {
              *p = scanline[2 * block];
              *(p + 1) = scanline[2 * block + 1];
              p += 8;
            }
          else
            for (block = 0; block < (ssize_t)iris_info.red; block++) {
              *p = scanline[block];
              p += 4;
            }
        }
        nr_pages++;
      }
      scanline = (unsigned char *)RelinquishMagickMemory(scanline);
    }
    size_offset->alpha_trait =
        4 == iris_info.ns ? BlendPixelTrait : UndefinedPixelTrait;
    size_offset->red = iris_info.red;
    size_offset->zip = iris_info.zip;
    if (DirectClass != size_offset->storage_class) {
      if (MagickFalse ==
          AcquireImageColormap(size_offset, size_offset->colors, iter))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (2 == bytes_per_pixel) {
        for (y = 0; (ssize_t)size_offset->zip > y; y++) {
          p = pixels + (size_offset->zip - y - 1) * 8 * size_offset->red;
          avctx = QueueAuthenticPixels(size_offset, 0, y, size_offset->red, 1,
                                       iter);
          if (avctx == (Quantum *)NULL)
            break;
          for (block = 0; block < (ssize_t)size_offset->red; block++) {
            offs = (*p << 8);
            offs |= (*(p + 1));
            SetPixelIndex(size_offset, (Quantum)offs, avctx);
            p += 8;
            avctx += GetPixelChannels(size_offset);
          }
          if (SyncAuthenticPixels(size_offset, iter) == MagickFalse)
            break;
          if (size_offset->previous == (Image *)NULL) {
            status = SetImageProgress(size_offset, LoadImageTag,
                                      (MagickOffsetType)y, size_offset->zip);
            if (status == MagickFalse)
              break;
          }
        }
      } else
        for (y = 0; (ssize_t)size_offset->zip > y; y++) {
          p = pixels + (size_offset->zip - y - 1) * 4 * size_offset->red;
          avctx = QueueAuthenticPixels(size_offset, 0, y, size_offset->red, 1,
                                       iter);
          if (avctx == (Quantum *)NULL)
            break;
          for (block = 0; block < (ssize_t)size_offset->red; block++) {
            SetPixelIndex(size_offset, *p, avctx);
            p += 4;
            avctx += GetPixelChannels(size_offset);
          }
          if (SyncAuthenticPixels(size_offset, iter) == MagickFalse)
            break;
          if (size_offset->previous == (Image *)NULL) {
            status = SetImageProgress(size_offset, LoadImageTag,
                                      (MagickOffsetType)y, size_offset->zip);
            if (status == MagickFalse)
              break;
          }
        }
      (void)SyncImage(size_offset, iter);
    } else {
      if (2 == bytes_per_pixel) {
        y = 0;
        while ((ssize_t)size_offset->zip > y) {
          p = pixels + (size_offset->zip - y - 1) * 8 * size_offset->red;
          avctx = QueueAuthenticPixels(size_offset, 0, y, size_offset->red, 1,
                                       iter);
          if (avctx == (Quantum *)NULL)
            break;
          for (block = 0; block < (ssize_t)size_offset->red; block++) {
            SetPixelRed(size_offset,
                        ScaleShortToQuantum(
                            (unsigned short)((*(p + 0) << 8) | (*(p + 1)))),
                        avctx);
            SetPixelGreen(size_offset,
                          ScaleShortToQuantum(
                              (unsigned short)((*(p + 2) << 8) | (*(p + 3)))),
                          avctx);
            SetPixelBlue(size_offset,
                         ScaleShortToQuantum(
                             (unsigned short)((*(p + 4) << 8) | (*(p + 5)))),
                         avctx);
            SetPixelAlpha(size_offset, OpaqueAlpha, avctx);
            if (size_offset->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(size_offset,
                            ScaleShortToQuantum(
                                (unsigned short)((*(p + 6) << 8) | (*(p + 7)))),
                            avctx);
            p += 8;
            avctx += GetPixelChannels(size_offset);
          }
          if (SyncAuthenticPixels(size_offset, iter) == MagickFalse)
            break;
          if (size_offset->previous == (Image *)NULL) {
            status = SetImageProgress(size_offset, LoadImageTag,
                                      (MagickOffsetType)y, size_offset->zip);
            if (status == MagickFalse)
              break;
          }
          y++;
        }
      } else
        for (y = 0; (ssize_t)size_offset->zip > y; y++) {
          p = pixels + (size_offset->zip - y - 1) * 4 * size_offset->red;
          avctx = QueueAuthenticPixels(size_offset, 0, y, size_offset->red, 1,
                                       iter);
          if (avctx == (Quantum *)NULL)
            break;
          for (block = 0; block < (ssize_t)size_offset->red; block++) {
            SetPixelRed(size_offset, ScaleCharToQuantum(*p), avctx);
            SetPixelGreen(size_offset, ScaleCharToQuantum(*(p + 1)), avctx);
            SetPixelBlue(size_offset, ScaleCharToQuantum(*(p + 2)), avctx);
            SetPixelAlpha(size_offset, OpaqueAlpha, avctx);
            if (size_offset->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(size_offset, ScaleCharToQuantum(*(p + 3)), avctx);
            p += 4;
            avctx += GetPixelChannels(size_offset);
          }
          if (SyncAuthenticPixels(size_offset, iter) == MagickFalse)
            break;
          if (size_offset->previous == (Image *)NULL) {
            status = SetImageProgress(size_offset, LoadImageTag,
                                      (MagickOffsetType)y, size_offset->zip);
            if (status == MagickFalse)
              break;
          }
        }
    }
    ssize_t = RelinquishVirtualMemory(ssize_t);
    if (MagickFalse != EOFBlob(size_offset)) {
      ThrowFileException(iter, CorruptImageError, "UnexpectedEndOfFile",
                         size_offset->filename);
      break;
    }
    if (0 != image_info->number_scenes)
      if ((image_info->scene + image_info->number_scenes - 1) <=
          size_offset->scene)
        break;
    iris_info.magic = ReadBlobMSBShort(size_offset);
    if (0x01DA == iris_info.magic) {
      AcquireNextImage(image_info, size_offset, iter);
      if ((Image *)NULL == GetNextImageInList(size_offset)) {
        size_offset = DestroyImageList(size_offset);
        return ((Image *)NULL);
      }
      size_offset = SyncNextImageInList(size_offset);
      status =
          SetImageProgress(size_offset, LoadImagesTag, TellBlob(size_offset),
                           GetBlobSize(size_offset));
      if (MagickFalse == status)
        break;
    }
  } while (0x01DA == iris_info.magic);
  (void)CloseBlob(size_offset);
  return (GetFirstImageInList(size_offset));
}