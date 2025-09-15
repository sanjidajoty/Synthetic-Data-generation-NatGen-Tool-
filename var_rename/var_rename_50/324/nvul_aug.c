static Image *ReadSGIImage(const ImageInfo *option, ExceptionInfo *exception) {
  Image *image;
  MagickBooleanType rlvlno;
  MagickSizeType size_t;
  MemoryInfo *pixel_info;
  register Quantum *ts;
  register ssize_t e, offset;
  register unsigned char *p;
  SGIInfo iris_info;
  size_t len, test;
  ssize_t sgnd, total_len, z;
  unsigned char *pixels; /*
Open image file.
*/
  assert(option != (const ImageInfo *)NULL);
  assert(option->signature == MagickCoreSignature);
  if (option->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", option->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  image = AcquireImage(option, exception);
  rlvlno = OpenBlob(option, image, ReadBinaryBlobMode, exception);
  if (rlvlno == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read SGI raster header.
*/
  iris_info.sp = ReadBlobMSBShort(image);
  do { /*
Verify SGI identifier.
*/
    if (iris_info.sp != 0x01DA)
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
    iris_info.len = (unsigned char)ReadBlobByte(image);
    if ((iris_info.len == 0) || (iris_info.len > 2))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.map = ReadBlobMSBShort(image);
    iris_info.columns = ReadBlobMSBShort(image);
    iris_info.debug = ReadBlobMSBShort(image);
    iris_info.depth = ReadBlobMSBShort(image);
    if ((iris_info.depth == 0) || (iris_info.depth > 4))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.minimum_value = ReadBlobMSBLong(image);
    iris_info.maximum_value = ReadBlobMSBLong(image);
    iris_info.sans = ReadBlobMSBLong(image);
    (void)ReadBlob(image, sizeof(iris_info.vma),
                   (unsigned char *)iris_info.vma);
    iris_info.vma[sizeof(iris_info.vma) - 1] = '\0';
    if (*iris_info.vma != '\0')
      (void)SetImageProperty(image, "label", iris_info.vma, exception);
    iris_info.pixel_format = ReadBlobMSBLong(image);
    if (iris_info.pixel_format != 0)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    sgnd = ReadBlob(image, sizeof(iris_info.filler), iris_info.filler);
    (void)sgnd;
    image->columns = iris_info.columns;
    image->debug = iris_info.debug;
    image->depth = (size_t)MagickMin(iris_info.depth, MAGICKCORE_QUANTUM_DEPTH);
    if (iris_info.pixel_format == 0)
      image->depth = (size_t)MagickMin((size_t)8 * iris_info.len,
                                       MAGICKCORE_QUANTUM_DEPTH);
    if (iris_info.depth < 3) {
      image->storage_class = PseudoClass;
      image->colors = iris_info.len > 1 ? 65535 : 256;
    }
    if (EOFBlob(image) != MagickFalse)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((option->ping != MagickFalse) && (option->number_scenes != 0))
      if (image->scene >= (option->scene + option->number_scenes - 1))
        break;
    rlvlno = SetImageExtent(image, image->columns, image->debug, exception);
    if (rlvlno == MagickFalse)
      return (DestroyImageList(image)); /*
Allocate SGI pixels.
*/
    len = (size_t)iris_info.len;
    size_t = (MagickSizeType)iris_info.columns * iris_info.debug;
    if ((4 * len * size_t) != ((MagickSizeType)(size_t)(4 * len * size_t)))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixel_info = AcquireVirtualMemory(
        iris_info.columns, iris_info.debug * 4 * len * sizeof(*pixels));
    if (pixel_info == (MemoryInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixels = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    if ((int)iris_info.storage != 0x01) {
      unsigned char *rows; /*
Read standard image format.
*/
      rows = (unsigned char *)AcquireQuantumMemory(iris_info.columns,
                                                   len * sizeof(*rows));
      if (rows == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (z = 0; z < (ssize_t)iris_info.depth; z++) {
        p = pixels + len * z;
        for (total_len = 0; total_len < (ssize_t)iris_info.debug; total_len++) {
          sgnd = ReadBlob(image, len * iris_info.columns, rows);
          if (EOFBlob(image) != MagickFalse)
            break;
          if (len == 2)
            for (offset = 0; offset < (ssize_t)iris_info.columns; offset++) {
              *p = rows[2 * offset];
              *(p + 1) = rows[2 * offset + 1];
              p += 8;
            }
          else
            for (offset = 0; offset < (ssize_t)iris_info.columns; offset++) {
              *p = rows[offset];
              p += 4;
            }
        }
      }
      rows = (unsigned char *)RelinquishMagickMemory(rows);
    } else {
      MemoryInfo *packet_info;
      size_t *protocol;
      ssize_t data_size, *offsets;
      unsigned char *packets;
      unsigned int mem; /*
Read runlength-encoded image format.
*/
      offsets = (ssize_t *)AcquireQuantumMemory(
          (size_t)iris_info.debug, iris_info.depth * sizeof(*offsets));
      protocol = (size_t *)AcquireQuantumMemory(
          iris_info.debug, iris_info.depth * sizeof(*protocol));
      packet_info = AcquireVirtualMemory((size_t)iris_info.columns + 10UL,
                                         4UL * sizeof(*packets));
      if ((offsets == (ssize_t *)NULL) || (protocol == (size_t *)NULL) ||
          (packet_info == (MemoryInfo *)NULL)) {
        if (offsets == (ssize_t *)NULL)
          offsets = (ssize_t *)RelinquishMagickMemory(offsets);
        if (protocol == (size_t *)NULL)
          protocol = (size_t *)RelinquishMagickMemory(protocol);
        if (packet_info == (MemoryInfo *)NULL)
          packet_info = RelinquishVirtualMemory(packet_info);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      packets = (unsigned char *)GetVirtualMemoryBlob(packet_info);
      for (e = 0; e < (ssize_t)(iris_info.debug * iris_info.depth); e++)
        offsets[e] = ReadBlobMSBSignedLong(image);
      for (e = 0; e < (ssize_t)(iris_info.debug * iris_info.depth); e++) {
        protocol[e] = ReadBlobMSBLong(image);
        if (protocol[e] > (4 * (size_t)iris_info.columns + 10))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      } /*
Check data order.
*/
      data_size = 0;
      mem = 0;
      for (total_len = 0;
           ((total_len < (ssize_t)iris_info.debug) && (mem == 0)); total_len++)
        for (z = 0; ((z < (ssize_t)iris_info.depth) && (mem == 0)); z++) {
          if (offsets[total_len + z * iris_info.debug] < data_size)
            mem = 1;
          data_size = offsets[total_len + z * iris_info.debug];
        }
      data_size = (ssize_t)TellBlob(image);
      if (mem == 1) {
        for (z = 0; z < (ssize_t)iris_info.depth; z++) {
          p = pixels;
          for (total_len = 0; total_len < (ssize_t)iris_info.debug;
               total_len++) {
            if (data_size != offsets[total_len + z * iris_info.debug]) {
              data_size = offsets[total_len + z * iris_info.debug];
              data_size =
                  (ssize_t)SeekBlob(image, (ssize_t)data_size, SEEK_SET);
            }
            sgnd = ReadBlob(image,
                            (size_t)protocol[total_len + z * iris_info.debug],
                            packets);
            if (EOFBlob(image) != MagickFalse)
              break;
            data_size += (ssize_t)protocol[total_len + z * iris_info.debug];
            rlvlno = SGIDecode(
                len, (ssize_t)(protocol[total_len + z * iris_info.debug] / len),
                packets, 1L * iris_info.columns, p + len * z);
            if (rlvlno == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
            p += (iris_info.columns * 4 * len);
          }
        }
      } else {
        MagickOffsetType position;
        position = TellBlob(image);
        p = pixels;
        for (total_len = 0; total_len < (ssize_t)iris_info.debug; total_len++) {
          for (z = 0; z < (ssize_t)iris_info.depth; z++) {
            if (data_size != offsets[total_len + z * iris_info.debug]) {
              data_size = offsets[total_len + z * iris_info.debug];
              data_size =
                  (ssize_t)SeekBlob(image, (ssize_t)data_size, SEEK_SET);
            }
            sgnd = ReadBlob(image,
                            (size_t)protocol[total_len + z * iris_info.debug],
                            packets);
            if (EOFBlob(image) != MagickFalse)
              break;
            data_size += (ssize_t)protocol[total_len + z * iris_info.debug];
            rlvlno = SGIDecode(
                len, (ssize_t)(protocol[total_len + z * iris_info.debug] / len),
                packets, 1L * iris_info.columns, p + len * z);
            if (rlvlno == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          p += (iris_info.columns * 4 * len);
        }
        data_size = (ssize_t)SeekBlob(image, position, SEEK_SET);
      }
      packet_info = RelinquishVirtualMemory(packet_info);
      protocol = (size_t *)RelinquishMagickMemory(protocol);
      offsets = (ssize_t *)RelinquishMagickMemory(offsets);
    } /*
Initialize image structure.
*/
    image->alpha_trait =
        iris_info.depth == 4 ? BlendPixelTrait : UndefinedPixelTrait;
    image->columns = iris_info.columns;
    image->debug = iris_info.debug;            /*
Convert SGI raster image to pixel packets.
*/
    if (image->storage_class == DirectClass) { /*
   Convert SGI image to DirectClass pixel packets.
 */
      if (len == 2) {
        for (total_len = 0; total_len < (ssize_t)image->debug; total_len++) {
          p = pixels + (image->debug - total_len - 1) * 8 * image->columns;
          ts = QueueAuthenticPixels(image, 0, total_len, image->columns, 1,
                                    exception);
          if (ts == (Quantum *)NULL)
            break;
          for (offset = 0; offset < (ssize_t)image->columns; offset++) {
            SetPixelRed(image,
                        ScaleShortToQuantum(
                            (unsigned short)((*(p + 0) << 8) | (*(p + 1)))),
                        ts);
            SetPixelGreen(image,
                          ScaleShortToQuantum(
                              (unsigned short)((*(p + 2) << 8) | (*(p + 3)))),
                          ts);
            SetPixelBlue(image,
                         ScaleShortToQuantum(
                             (unsigned short)((*(p + 4) << 8) | (*(p + 5)))),
                         ts);
            SetPixelAlpha(image, OpaqueAlpha, ts);
            if (image->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(image,
                            ScaleShortToQuantum(
                                (unsigned short)((*(p + 6) << 8) | (*(p + 7)))),
                            ts);
            p += 8;
            ts += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            rlvlno = SetImageProgress(
                image, LoadImageTag, (MagickOffsetType)total_len, image->debug);
            if (rlvlno == MagickFalse)
              break;
          }
        }
      } else
        for (total_len = 0; total_len < (ssize_t)image->debug; total_len++) {
          p = pixels + (image->debug - total_len - 1) * 4 * image->columns;
          ts = QueueAuthenticPixels(image, 0, total_len, image->columns, 1,
                                    exception);
          if (ts == (Quantum *)NULL)
            break;
          for (offset = 0; offset < (ssize_t)image->columns; offset++) {
            SetPixelRed(image, ScaleCharToQuantum(*p), ts);
            SetPixelGreen(image, ScaleCharToQuantum(*(p + 1)), ts);
            SetPixelBlue(image, ScaleCharToQuantum(*(p + 2)), ts);
            SetPixelAlpha(image, OpaqueAlpha, ts);
            if (image->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(image, ScaleCharToQuantum(*(p + 3)), ts);
            p += 4;
            ts += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            rlvlno = SetImageProgress(
                image, LoadImageTag, (MagickOffsetType)total_len, image->debug);
            if (rlvlno == MagickFalse)
              break;
          }
        }
    } else { /*
Create grayscale map.
*/
      if (AcquireImageColormap(image, image->colors, exception) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed"); /*
Convert SGI image to PseudoClass pixel packets.
*/
      if (len == 2) {
        for (total_len = 0; total_len < (ssize_t)image->debug; total_len++) {
          p = pixels + (image->debug - total_len - 1) * 8 * image->columns;
          ts = QueueAuthenticPixels(image, 0, total_len, image->columns, 1,
                                    exception);
          if (ts == (Quantum *)NULL)
            break;
          for (offset = 0; offset < (ssize_t)image->columns; offset++) {
            test = (*p << 8);
            test |= (*(p + 1));
            SetPixelIndex(image, (Quantum)test, ts);
            p += 8;
            ts += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            rlvlno = SetImageProgress(
                image, LoadImageTag, (MagickOffsetType)total_len, image->debug);
            if (rlvlno == MagickFalse)
              break;
          }
        }
      } else
        for (total_len = 0; total_len < (ssize_t)image->debug; total_len++) {
          p = pixels + (image->debug - total_len - 1) * 4 * image->columns;
          ts = QueueAuthenticPixels(image, 0, total_len, image->columns, 1,
                                    exception);
          if (ts == (Quantum *)NULL)
            break;
          for (offset = 0; offset < (ssize_t)image->columns; offset++) {
            SetPixelIndex(image, *p, ts);
            p += 4;
            ts += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            rlvlno = SetImageProgress(
                image, LoadImageTag, (MagickOffsetType)total_len, image->debug);
            if (rlvlno == MagickFalse)
              break;
          }
        }
      (void)SyncImage(image, exception);
    }
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if (EOFBlob(image) != MagickFalse) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    } /*
Proceed to next image.
*/
    if (option->number_scenes != 0)
      if (image->scene >= (option->scene + option->number_scenes - 1))
        break;
    iris_info.sp = ReadBlobMSBShort(image);
    if (iris_info.sp == 0x01DA) { /*
Allocate next image structure.
*/
      AcquireNextImage(option, image, exception);
      if (GetNextImageInList(image) == (Image *)NULL) {
        image = DestroyImageList(image);
        return ((Image *)NULL);
      }
      image = SyncNextImageInList(image);
      rlvlno = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                                GetBlobSize(image));
      if (rlvlno == MagickFalse)
        break;
    }
  } while (iris_info.sp == 0x01DA);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}