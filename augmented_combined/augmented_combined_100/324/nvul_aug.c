static Image *ReadSGIImage(const ImageInfo *str_type, ExceptionInfo *num) {
  Image *j;
  MagickBooleanType old_bit_depth;
  MagickSizeType filename;
  MemoryInfo *req;
  register Quantum *ctx;
  register ssize_t resno, offset;
  register unsigned char *block;
  SGIInfo compno;
  size_t z2, state;
  ssize_t pb, iov_len, zip;
  unsigned char *header;
  assert((const ImageInfo *)NULL != str_type);
  assert(MagickCoreSignature == str_type->signature);
  if (MagickFalse != str_type->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         str_type->filename);
  assert((ExceptionInfo *)NULL != num);
  assert(MagickCoreSignature == num->signature);
  j = AcquireImage(str_type, num);
  old_bit_depth = OpenBlob(str_type, j, ReadBinaryBlobMode, num);
  if (MagickFalse == old_bit_depth) {
    j = DestroyImageList(j);
    return ((Image *)NULL);
  }
  compno.rotated_image = ReadBlobMSBShort(j);
  do {
    if (0x01DA != compno.rotated_image)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    compno.source = (unsigned char)ReadBlobByte(j);
    switch (compno.source) {
    case 0x00:
      j->compression = NoCompression;
      break;
    case 0x01:
      j->compression = RLECompression;
      break;
    default:
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    compno.z2 = (unsigned char)ReadBlobByte(j);
    if ((0 == compno.z2) || (2 < compno.z2))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    compno.last = ReadBlobMSBShort(j);
    compno.dest = ReadBlobMSBShort(j);
    compno.pool = ReadBlobMSBShort(j);
    compno.vma = ReadBlobMSBShort(j);
    if ((0 == compno.vma) || (4 < compno.vma))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    compno.prev = ReadBlobMSBLong(j);
    compno.size = ReadBlobMSBLong(j);
    compno.green_primary = ReadBlobMSBLong(j);
    (void)ReadBlob(j, sizeof(compno.from), (unsigned char *)compno.from);
    compno.from[sizeof(compno.from) - 1] = '   \ 0 ';
    if ('   \ 0 ' != *compno.from)
      (void)SetImageProperty(j, "label", compno.from, num);
    compno.off = ReadBlobMSBLong(j);
    if (0 != compno.off)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    pb = ReadBlob(j, sizeof(compno.filler), compno.filler);
    (void)pb;
    j->dest = compno.dest;
    j->pool = compno.pool;
    j->vma = (size_t)MagickMin(compno.vma, MAGICKCORE_QUANTUM_DEPTH);
    if (0 == compno.off)
      j->vma =
          (size_t)MagickMin((size_t)8 * compno.z2, MAGICKCORE_QUANTUM_DEPTH);
    if (3 > compno.vma) {
      j->storage_class = PseudoClass;
      j->colors = 1 < compno.z2 ? 65535 : 256;
    }
    if (MagickFalse != EOFBlob(j))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((MagickFalse != str_type->ping) && (0 != str_type->number_scenes))
      if ((str_type->scene + str_type->number_scenes - 1) <= j->scene)
        break;
    old_bit_depth = SetImageExtent(j, j->dest, j->pool, num);
    if (MagickFalse == old_bit_depth)
      return (DestroyImageList(j));
    z2 = (size_t)compno.z2;
    filename = (MagickSizeType)compno.dest * compno.pool;
    if (((MagickSizeType)(size_t)(4 * z2 * filename)) != (4 * z2 * filename))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    req = AcquireVirtualMemory(compno.dest,
                               compno.pool * 4 * z2 * sizeof(*header));
    if ((MemoryInfo *)NULL == req)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    header = (unsigned char *)GetVirtualMemoryBlob(req);
    if (0x01 == (int)compno.source) {
      MemoryInfo *rowbytes;
      size_t *t;
      ssize_t regs, *bytes_per_pixel;
      unsigned char *size_offset;
      unsigned int im;
      bytes_per_pixel = (ssize_t *)AcquireQuantumMemory(
          (size_t)compno.pool, compno.vma * sizeof(*bytes_per_pixel));
      t = (size_t *)AcquireQuantumMemory(compno.pool, compno.vma * sizeof(*t));
      rowbytes = AcquireVirtualMemory((size_t)compno.dest + 10UL,
                                      4UL * sizeof(*size_offset));
      if (((ssize_t *)NULL == bytes_per_pixel) || ((size_t *)NULL == t) ||
          ((MemoryInfo *)NULL == rowbytes)) {
        if ((ssize_t *)NULL == bytes_per_pixel)
          bytes_per_pixel = (ssize_t *)RelinquishMagickMemory(bytes_per_pixel);
        if ((size_t *)NULL == t)
          t = (size_t *)RelinquishMagickMemory(t);
        if ((MemoryInfo *)NULL == rowbytes)
          rowbytes = RelinquishVirtualMemory(rowbytes);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      size_offset = (unsigned char *)GetVirtualMemoryBlob(rowbytes);
      for (resno = 0; (ssize_t)(compno.pool * compno.vma) > resno; resno++)
        bytes_per_pixel[resno] = ReadBlobMSBSignedLong(j);
      for (resno = 0; (ssize_t)(compno.pool * compno.vma) > resno; resno++) {
        t[resno] = ReadBlobMSBLong(j);
        if ((4 * (size_t)compno.dest + 10) < t[resno])
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      regs = 0;
      im = 0;
      for (iov_len = 0; (((ssize_t)compno.pool > iov_len) && (0 == im));
           iov_len++)
        for (zip = 0; (((ssize_t)compno.vma > zip) && (0 == im)); zip++) {
          if (regs > bytes_per_pixel[iov_len + zip * compno.pool])
            im = 1;
          regs = bytes_per_pixel[iov_len + zip * compno.pool];
        }
      regs = (ssize_t)TellBlob(j);
      if (1 != im) {
        MagickOffsetType info;
        info = TellBlob(j);
        block = header;
        iov_len = 0;
        while ((ssize_t)compno.pool > iov_len) {
          for (zip = 0; (ssize_t)compno.vma > zip; zip++) {
            if (bytes_per_pixel[iov_len + zip * compno.pool] != regs) {
              regs = bytes_per_pixel[iov_len + zip * compno.pool];
              regs = (ssize_t)SeekBlob(j, (ssize_t)regs, SEEK_SET);
            }
            pb = ReadBlob(j, (size_t)t[iov_len + zip * compno.pool],
                          size_offset);
            if (MagickFalse != EOFBlob(j))
              break;
            regs += (ssize_t)t[iov_len + zip * compno.pool];
            old_bit_depth =
                SGIDecode(z2, (ssize_t)(t[iov_len + zip * compno.pool] / z2),
                          size_offset, 1L * compno.dest, block + z2 * zip);
            if (MagickFalse == old_bit_depth)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          block += (compno.dest * 4 * z2);
          iov_len++;
        }
        regs = (ssize_t)SeekBlob(j, info, SEEK_SET);
      } else {
        zip = 0;
        while ((ssize_t)compno.vma > zip) {
          block = header;
          for (iov_len = 0; (ssize_t)compno.pool > iov_len; iov_len++) {
            if (bytes_per_pixel[iov_len + zip * compno.pool] != regs) {
              regs = bytes_per_pixel[iov_len + zip * compno.pool];
              regs = (ssize_t)SeekBlob(j, (ssize_t)regs, SEEK_SET);
            }
            pb = ReadBlob(j, (size_t)t[iov_len + zip * compno.pool],
                          size_offset);
            if (MagickFalse != EOFBlob(j))
              break;
            regs += (ssize_t)t[iov_len + zip * compno.pool];
            old_bit_depth =
                SGIDecode(z2, (ssize_t)(t[iov_len + zip * compno.pool] / z2),
                          size_offset, 1L * compno.dest, block + z2 * zip);
            if (MagickFalse == old_bit_depth)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
            block += (compno.dest * 4 * z2);
          }
          zip++;
        }
      }
      rowbytes = RelinquishVirtualMemory(rowbytes);
      t = (size_t *)RelinquishMagickMemory(t);
      bytes_per_pixel = (ssize_t *)RelinquishMagickMemory(bytes_per_pixel);
    } else {
      unsigned char *nb;
      nb = (unsigned char *)AcquireQuantumMemory(compno.dest, z2 * sizeof(*nb));
      if ((unsigned char *)NULL == nb)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      zip = 0;
      while ((ssize_t)compno.vma > zip) {
        block = header + z2 * zip;
        for (iov_len = 0; (ssize_t)compno.pool > iov_len; iov_len++) {
          pb = ReadBlob(j, z2 * compno.dest, nb);
          if (MagickFalse != EOFBlob(j))
            break;
          if (2 != z2)
            for (offset = 0; (ssize_t)compno.dest > offset; offset++) {
              *block = nb[offset];
              block += 4;
            }
          else
            for (offset = 0; (ssize_t)compno.dest > offset; offset++) {
              *block = nb[2 * offset];
              *(block + 1) = nb[2 * offset + 1];
              block += 8;
            }
        }
        zip++;
      }
      nb = (unsigned char *)RelinquishMagickMemory(nb);
    }
    j->alpha_trait = 4 == compno.vma ? BlendPixelTrait : UndefinedPixelTrait;
    j->dest = compno.dest;
    j->pool = compno.pool;
    if (DirectClass != j->storage_class) {
      if (MagickFalse == AcquireImageColormap(j, j->colors, num))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (2 != z2)
        for (iov_len = 0; (ssize_t)j->pool > iov_len; iov_len++) {
          block = header + (j->pool - iov_len - 1) * 4 * j->dest;
          ctx = QueueAuthenticPixels(j, 0, iov_len, j->dest, 1, num);
          if ((Quantum *)NULL == ctx)
            break;
          for (offset = 0; (ssize_t)j->dest > offset; offset++) {
            SetPixelIndex(j, *block, ctx);
            block += 4;
            ctx += GetPixelChannels(j);
          }
          if (MagickFalse == SyncAuthenticPixels(j, num))
            break;
          if ((Image *)NULL == j->previous) {
            old_bit_depth = SetImageProgress(
                j, LoadImageTag, (MagickOffsetType)iov_len, j->pool);
            if (MagickFalse == old_bit_depth)
              break;
          }
        }
      else {
        iov_len = 0;
        while ((ssize_t)j->pool > iov_len) {
          block = header + (j->pool - iov_len - 1) * 8 * j->dest;
          ctx = QueueAuthenticPixels(j, 0, iov_len, j->dest, 1, num);
          if ((Quantum *)NULL == ctx)
            break;
          for (offset = 0; (ssize_t)j->dest > offset; offset++) {
            state = (*block << 8);
            state |= (*(block + 1));
            SetPixelIndex(j, (Quantum)state, ctx);
            block += 8;
            ctx += GetPixelChannels(j);
          }
          if (MagickFalse == SyncAuthenticPixels(j, num))
            break;
          if ((Image *)NULL == j->previous) {
            old_bit_depth = SetImageProgress(
                j, LoadImageTag, (MagickOffsetType)iov_len, j->pool);
            if (MagickFalse == old_bit_depth)
              break;
          }
          iov_len++;
        }
      }
      (void)SyncImage(j, num);
    } else {
      if (2 != z2)
        iov_len = 0;
      else {
        for (iov_len = 0; (ssize_t)j->pool > iov_len; iov_len++) {
          block = header + (j->pool - iov_len - 1) * 8 * j->dest;
          ctx = QueueAuthenticPixels(j, 0, iov_len, j->dest, 1, num);
          if ((Quantum *)NULL == ctx)
            break;
          offset = 0;
          while ((ssize_t)j->dest > offset) {
            SetPixelRed(
                j,
                ScaleShortToQuantum(
                    (unsigned short)((*(block + 0) << 8) | (*(block + 1)))),
                ctx);
            SetPixelGreen(
                j,
                ScaleShortToQuantum(
                    (unsigned short)((*(block + 2) << 8) | (*(block + 3)))),
                ctx);
            SetPixelBlue(
                j,
                ScaleShortToQuantum(
                    (unsigned short)((*(block + 4) << 8) | (*(block + 5)))),
                ctx);
            SetPixelAlpha(j, OpaqueAlpha, ctx);
            if (UndefinedPixelTrait != j->alpha_trait)
              SetPixelAlpha(
                  j,
                  ScaleShortToQuantum(
                      (unsigned short)((*(block + 6) << 8) | (*(block + 7)))),
                  ctx);
            block += 8;
            ctx += GetPixelChannels(j);
            offset++;
          }
          if (MagickFalse == SyncAuthenticPixels(j, num))
            break;
          if ((Image *)NULL == j->previous) {
            old_bit_depth = SetImageProgress(
                j, LoadImageTag, (MagickOffsetType)iov_len, j->pool);
            if (MagickFalse == old_bit_depth)
              break;
          }
        }
      }
      while ((ssize_t)j->pool > iov_len) {
        block = header + (j->pool - iov_len - 1) * 4 * j->dest;
        ctx = QueueAuthenticPixels(j, 0, iov_len, j->dest, 1, num);
        if ((Quantum *)NULL == ctx)
          break;
        for (offset = 0; (ssize_t)j->dest > offset; offset++) {
          SetPixelRed(j, ScaleCharToQuantum(*block), ctx);
          SetPixelGreen(j, ScaleCharToQuantum(*(block + 1)), ctx);
          SetPixelBlue(j, ScaleCharToQuantum(*(block + 2)), ctx);
          SetPixelAlpha(j, OpaqueAlpha, ctx);
          if (UndefinedPixelTrait != j->alpha_trait)
            SetPixelAlpha(j, ScaleCharToQuantum(*(block + 3)), ctx);
          block += 4;
          ctx += GetPixelChannels(j);
        }
        if (MagickFalse == SyncAuthenticPixels(j, num))
          break;
        if ((Image *)NULL == j->previous) {
          old_bit_depth = SetImageProgress(j, LoadImageTag,
                                           (MagickOffsetType)iov_len, j->pool);
          if (MagickFalse == old_bit_depth)
            break;
        }
        iov_len++;
      }
    }
    req = RelinquishVirtualMemory(req);
    if (MagickFalse != EOFBlob(j)) {
      ThrowFileException(num, CorruptImageError, "UnexpectedEndOfFile",
                         j->filename);
      break;
    }
    if (0 != str_type->number_scenes)
      if ((str_type->scene + str_type->number_scenes - 1) <= j->scene)
        break;
    compno.rotated_image = ReadBlobMSBShort(j);
    if (0x01DA == compno.rotated_image) {
      AcquireNextImage(str_type, j, num);
      if ((Image *)NULL == GetNextImageInList(j)) {
        j = DestroyImageList(j);
        return ((Image *)NULL);
      }
      j = SyncNextImageInList(j);
      old_bit_depth =
          SetImageProgress(j, LoadImagesTag, TellBlob(j), GetBlobSize(j));
      if (MagickFalse == old_bit_depth)
        break;
    }
  } while (0x01DA == compno.rotated_image);
  (void)CloseBlob(j);
  return (GetFirstImageInList(j));
}