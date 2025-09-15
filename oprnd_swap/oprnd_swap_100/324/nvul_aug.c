static Image *ReadSGIImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  Image *image;
  MagickBooleanType status;
  MagickSizeType number_pixels;
  MemoryInfo *pixel_info;
  register Quantum *q;
  register ssize_t i, x;
  register unsigned char *p;
  SGIInfo iris_info;
  size_t bytes_per_pixel, quantum;
  ssize_t count, y, z;
  unsigned char *pixels; /*
Open image file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  image = AcquireImage(image_info, exception);
  status = OpenBlob(image_info, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == status) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read SGI raster header.
*/
  iris_info.magic = ReadBlobMSBShort(image);
  do { /*
Verify SGI identifier.
*/
    if (0x01DA != iris_info.magic)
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
    iris_info.bytes_per_pixel = (unsigned char)ReadBlobByte(image);
    if ((0 == iris_info.bytes_per_pixel) || (2 < iris_info.bytes_per_pixel))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.dimension = ReadBlobMSBShort(image);
    iris_info.columns = ReadBlobMSBShort(image);
    iris_info.rows = ReadBlobMSBShort(image);
    iris_info.depth = ReadBlobMSBShort(image);
    if ((0 == iris_info.depth) || (4 < iris_info.depth))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.minimum_value = ReadBlobMSBLong(image);
    iris_info.maximum_value = ReadBlobMSBLong(image);
    iris_info.sans = ReadBlobMSBLong(image);
    (void)ReadBlob(image, sizeof(iris_info.name),
                   (unsigned char *)iris_info.name);
    iris_info.name[sizeof(iris_info.name) - 1] = '   \ 0 ';
    if ('   \ 0 ' != *iris_info.name)
      (void)SetImageProperty(image, "label", iris_info.name, exception);
    iris_info.pixel_format = ReadBlobMSBLong(image);
    if (0 != iris_info.pixel_format)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    count = ReadBlob(image, sizeof(iris_info.filler), iris_info.filler);
    (void)count;
    image->columns = iris_info.columns;
    image->rows = iris_info.rows;
    image->depth = (size_t)MagickMin(iris_info.depth, MAGICKCORE_QUANTUM_DEPTH);
    if (0 == iris_info.pixel_format)
      image->depth = (size_t)MagickMin((size_t)8 * iris_info.bytes_per_pixel,
                                       MAGICKCORE_QUANTUM_DEPTH);
    if (3 > iris_info.depth) {
      image->storage_class = PseudoClass;
      image->colors = 1 < iris_info.bytes_per_pixel ? 65535 : 256;
    }
    if (MagickFalse != EOFBlob(image))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((MagickFalse != image_info->ping) && (0 != image_info->number_scenes))
      if ((image_info->scene + image_info->number_scenes - 1) <= image->scene)
        break;
    status = SetImageExtent(image, image->columns, image->rows, exception);
    if (MagickFalse == status)
      return (DestroyImageList(image)); /*
Allocate SGI pixels.
*/
    bytes_per_pixel = (size_t)iris_info.bytes_per_pixel;
    number_pixels = (MagickSizeType)iris_info.columns * iris_info.rows;
    if (((MagickSizeType)(size_t)(4 * bytes_per_pixel * number_pixels)) !=
        (4 * bytes_per_pixel * number_pixels))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixel_info = AcquireVirtualMemory(iris_info.columns, iris_info.rows * 4 *
                                                             bytes_per_pixel *
                                                             sizeof(*pixels));
    if ((MemoryInfo *)NULL == pixel_info)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixels = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    if (0x01 != (int)iris_info.storage) {
      unsigned char *scanline; /*
Read standard image format.
*/
      scanline = (unsigned char *)AcquireQuantumMemory(
          iris_info.columns, bytes_per_pixel * sizeof(*scanline));
      if ((unsigned char *)NULL == scanline)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (z = 0; (ssize_t)iris_info.depth > z; z++) {
        p = pixels + bytes_per_pixel * z;
        for (y = 0; (ssize_t)iris_info.rows > y; y++) {
          count =
              ReadBlob(image, bytes_per_pixel * iris_info.columns, scanline);
          if (MagickFalse != EOFBlob(image))
            break;
          if (2 == bytes_per_pixel)
            for (x = 0; (ssize_t)iris_info.columns > x; x++) {
              *p = scanline[2 * x];
              *(p + 1) = scanline[2 * x + 1];
              p += 8;
            }
          else
            for (x = 0; (ssize_t)iris_info.columns > x; x++) {
              *p = scanline[x];
              p += 4;
            }
        }
      }
      scanline = (unsigned char *)RelinquishMagickMemory(scanline);
    } else {
      MemoryInfo *packet_info;
      size_t *runlength;
      ssize_t offset, *offsets;
      unsigned char *packets;
      unsigned int data_order; /*
Read runlength-encoded image format.
*/
      offsets = (ssize_t *)AcquireQuantumMemory(
          (size_t)iris_info.rows, iris_info.depth * sizeof(*offsets));
      runlength = (size_t *)AcquireQuantumMemory(
          iris_info.rows, iris_info.depth * sizeof(*runlength));
      packet_info = AcquireVirtualMemory((size_t)iris_info.columns + 10UL,
                                         4UL * sizeof(*packets));
      if (((ssize_t *)NULL == offsets) || ((size_t *)NULL == runlength) ||
          ((MemoryInfo *)NULL == packet_info)) {
        if ((ssize_t *)NULL == offsets)
          offsets = (ssize_t *)RelinquishMagickMemory(offsets);
        if ((size_t *)NULL == runlength)
          runlength = (size_t *)RelinquishMagickMemory(runlength);
        if ((MemoryInfo *)NULL == packet_info)
          packet_info = RelinquishVirtualMemory(packet_info);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      packets = (unsigned char *)GetVirtualMemoryBlob(packet_info);
      for (i = 0; (ssize_t)(iris_info.rows * iris_info.depth) > i; i++)
        offsets[i] = ReadBlobMSBSignedLong(image);
      for (i = 0; (ssize_t)(iris_info.rows * iris_info.depth) > i; i++) {
        runlength[i] = ReadBlobMSBLong(image);
        if ((4 * (size_t)iris_info.columns + 10) < runlength[i])
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      } /*
Check data order.
*/
      offset = 0;
      data_order = 0;
      for (y = 0; (((ssize_t)iris_info.rows > y) && (0 == data_order)); y++)
        for (z = 0; (((ssize_t)iris_info.depth > z) && (0 == data_order));
             z++) {
          if (offset > offsets[y + z * iris_info.rows])
            data_order = 1;
          offset = offsets[y + z * iris_info.rows];
        }
      offset = (ssize_t)TellBlob(image);
      if (1 == data_order) {
        for (z = 0; (ssize_t)iris_info.depth > z; z++) {
          p = pixels;
          for (y = 0; (ssize_t)iris_info.rows > y; y++) {
            if (offsets[y + z * iris_info.rows] != offset) {
              offset = offsets[y + z * iris_info.rows];
              offset = (ssize_t)SeekBlob(image, (ssize_t)offset, SEEK_SET);
            }
            count = ReadBlob(image, (size_t)runlength[y + z * iris_info.rows],
                             packets);
            if (MagickFalse != EOFBlob(image))
              break;
            offset += (ssize_t)runlength[y + z * iris_info.rows];
            status = SGIDecode(
                bytes_per_pixel,
                (ssize_t)(runlength[y + z * iris_info.rows] / bytes_per_pixel),
                packets, 1L * iris_info.columns, p + bytes_per_pixel * z);
            if (MagickFalse == status)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
            p += (iris_info.columns * 4 * bytes_per_pixel);
          }
        }
      } else {
        MagickOffsetType position;
        position = TellBlob(image);
        p = pixels;
        for (y = 0; (ssize_t)iris_info.rows > y; y++) {
          for (z = 0; (ssize_t)iris_info.depth > z; z++) {
            if (offsets[y + z * iris_info.rows] != offset) {
              offset = offsets[y + z * iris_info.rows];
              offset = (ssize_t)SeekBlob(image, (ssize_t)offset, SEEK_SET);
            }
            count = ReadBlob(image, (size_t)runlength[y + z * iris_info.rows],
                             packets);
            if (MagickFalse != EOFBlob(image))
              break;
            offset += (ssize_t)runlength[y + z * iris_info.rows];
            status = SGIDecode(
                bytes_per_pixel,
                (ssize_t)(runlength[y + z * iris_info.rows] / bytes_per_pixel),
                packets, 1L * iris_info.columns, p + bytes_per_pixel * z);
            if (MagickFalse == status)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          p += (iris_info.columns * 4 * bytes_per_pixel);
        }
        offset = (ssize_t)SeekBlob(image, position, SEEK_SET);
      }
      packet_info = RelinquishVirtualMemory(packet_info);
      runlength = (size_t *)RelinquishMagickMemory(runlength);
      offsets = (ssize_t *)RelinquishMagickMemory(offsets);
    } /*
Initialize image structure.
*/
    image->alpha_trait =
        4 == iris_info.depth ? BlendPixelTrait : UndefinedPixelTrait;
    image->columns = iris_info.columns;
    image->rows = iris_info.rows;              /*
Convert SGI raster image to pixel packets.
*/
    if (DirectClass == image->storage_class) { /*
   Convert SGI image to DirectClass pixel packets.
 */
      if (2 == bytes_per_pixel) {
        for (y = 0; (ssize_t)image->rows > y; y++) {
          p = pixels + (image->rows - y - 1) * 8 * image->columns;
          q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
          if ((Quantum *)NULL == q)
            break;
          for (x = 0; (ssize_t)image->columns > x; x++) {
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
            if (UndefinedPixelTrait != image->alpha_trait)
              SetPixelAlpha(image,
                            ScaleShortToQuantum(
                                (unsigned short)((*(p + 6) << 8) | (*(p + 7)))),
                            q);
            p += 8;
            q += GetPixelChannels(image);
          }
          if (MagickFalse == SyncAuthenticPixels(image, exception))
            break;
          if ((Image *)NULL == image->previous) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (MagickFalse == status)
              break;
          }
        }
      } else
        for (y = 0; (ssize_t)image->rows > y; y++) {
          p = pixels + (image->rows - y - 1) * 4 * image->columns;
          q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
          if ((Quantum *)NULL == q)
            break;
          for (x = 0; (ssize_t)image->columns > x; x++) {
            SetPixelRed(image, ScaleCharToQuantum(*p), q);
            SetPixelGreen(image, ScaleCharToQuantum(*(p + 1)), q);
            SetPixelBlue(image, ScaleCharToQuantum(*(p + 2)), q);
            SetPixelAlpha(image, OpaqueAlpha, q);
            if (UndefinedPixelTrait != image->alpha_trait)
              SetPixelAlpha(image, ScaleCharToQuantum(*(p + 3)), q);
            p += 4;
            q += GetPixelChannels(image);
          }
          if (MagickFalse == SyncAuthenticPixels(image, exception))
            break;
          if ((Image *)NULL == image->previous) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (MagickFalse == status)
              break;
          }
        }
    } else { /*
Create grayscale map.
*/
      if (MagickFalse == AcquireImageColormap(image, image->colors, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed"); /*
Convert SGI image to PseudoClass pixel packets.
*/
      if (2 == bytes_per_pixel) {
        for (y = 0; (ssize_t)image->rows > y; y++) {
          p = pixels + (image->rows - y - 1) * 8 * image->columns;
          q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
          if ((Quantum *)NULL == q)
            break;
          for (x = 0; (ssize_t)image->columns > x; x++) {
            quantum = (*p << 8);
            quantum |= (*(p + 1));
            SetPixelIndex(image, (Quantum)quantum, q);
            p += 8;
            q += GetPixelChannels(image);
          }
          if (MagickFalse == SyncAuthenticPixels(image, exception))
            break;
          if ((Image *)NULL == image->previous) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (MagickFalse == status)
              break;
          }
        }
      } else
        for (y = 0; (ssize_t)image->rows > y; y++) {
          p = pixels + (image->rows - y - 1) * 4 * image->columns;
          q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
          if ((Quantum *)NULL == q)
            break;
          for (x = 0; (ssize_t)image->columns > x; x++) {
            SetPixelIndex(image, *p, q);
            p += 4;
            q += GetPixelChannels(image);
          }
          if (MagickFalse == SyncAuthenticPixels(image, exception))
            break;
          if ((Image *)NULL == image->previous) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (MagickFalse == status)
              break;
          }
        }
      (void)SyncImage(image, exception);
    }
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    } /*
Proceed to next image.
*/
    if (0 != image_info->number_scenes)
      if ((image_info->scene + image_info->number_scenes - 1) <= image->scene)
        break;
    iris_info.magic = ReadBlobMSBShort(image);
    if (0x01DA == iris_info.magic) { /*
Allocate next image structure.
*/
      AcquireNextImage(image_info, image, exception);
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
  } while (0x01DA == iris_info.magic);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}