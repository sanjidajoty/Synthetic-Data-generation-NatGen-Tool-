static Image *ReadSUNImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
#define RMT_EQUAL_RGB 1 #define RMT_NONE 0 #define RMT_RAW 2 #define RT_STANDARD 1 #define RT_ENCODED 2 #define RT_FORMAT_RGB 3 typedef struct
      _SUNInfo {
    unsigned int magic, width, height, depth, length, type, maptype, maplength;
  } SUNInfo;
  Image *image;
  int bit;
  MagickBooleanType status;
  MagickSizeType number_pixels;
  register Quantum *q;
  register ssize_t i, x;
  register unsigned char *p;
  size_t bytes_per_line, extent, height, length;
  ssize_t count, y;
  SUNInfo sun_info;
  unsigned char *sun_data, *sun_pixels; /*
Open image file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickSignature == exception->signature);
  image = AcquireImage(image_info, exception);
  status = OpenBlob(image_info, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == status) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read SUN raster header.
*/
  (void)ResetMagickMemory(&sun_info, 0, sizeof(sun_info));
  sun_info.magic = ReadBlobMSBLong(image);
  do { /*
Verify SUN identifier.
*/
    if (0x59a66a95 != sun_info.magic)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    sun_info.width = ReadBlobMSBLong(image);
    sun_info.height = ReadBlobMSBLong(image);
    sun_info.depth = ReadBlobMSBLong(image);
    sun_info.length = ReadBlobMSBLong(image);
    sun_info.type = ReadBlobMSBLong(image);
    sun_info.maptype = ReadBlobMSBLong(image);
    sun_info.maplength = ReadBlobMSBLong(image);
    extent = sun_info.height * sun_info.width;
    if ((0 != sun_info.height) && (extent / sun_info.height != sun_info.width))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RT_STANDARD != sun_info.type) && (RT_ENCODED != sun_info.type) &&
        (RT_FORMAT_RGB != sun_info.type))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RMT_NONE == sun_info.maptype) && (0 != sun_info.maplength))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((0 == sun_info.depth) || (32 < sun_info.depth))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RMT_NONE != sun_info.maptype) && (RMT_EQUAL_RGB != sun_info.maptype) &&
        (RMT_RAW != sun_info.maptype))
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    image->columns = sun_info.width;
    image->rows = sun_info.height;
    image->depth =
        8 >= sun_info.depth ? sun_info.depth : MAGICKCORE_QUANTUM_DEPTH;
    if (24 > sun_info.depth) {
      size_t one;
      image->colors = sun_info.maplength;
      one = 1;
      if (RMT_NONE == sun_info.maptype)
        image->colors = one << sun_info.depth;
      if (RMT_EQUAL_RGB == sun_info.maptype)
        image->colors = sun_info.maplength / 3;
      if (MagickFalse == AcquireImageColormap(image, image->colors, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    }
    switch (sun_info.maptype) {
    case RMT_NONE:
      break;
    case RMT_EQUAL_RGB: {
      unsigned char *sun_colormap; /*
Read SUN raster colormap.
*/
      sun_colormap = (unsigned char *)AcquireQuantumMemory(
          image->colors, sizeof(*sun_colormap));
      if ((unsigned char *)NULL == sun_colormap)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      count = ReadBlob(image, image->colors, sun_colormap);
      if ((ssize_t)image->colors != count)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; (ssize_t)image->colors > i; i++)
        image->colormap[i].red =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
      count = ReadBlob(image, image->colors, sun_colormap);
      if ((ssize_t)image->colors != count)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; (ssize_t)image->colors > i; i++)
        image->colormap[i].green =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
      count = ReadBlob(image, image->colors, sun_colormap);
      if ((ssize_t)image->colors != count)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; (ssize_t)image->colors > i; i++)
        image->colormap[i].blue =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
      sun_colormap = (unsigned char *)RelinquishMagickMemory(sun_colormap);
      break;
    }
    case RMT_RAW: {
      unsigned char *sun_colormap; /*
Read SUN raster colormap.
*/
      sun_colormap = (unsigned char *)AcquireQuantumMemory(
          sun_info.maplength, sizeof(*sun_colormap));
      if ((unsigned char *)NULL == sun_colormap)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      count = ReadBlob(image, sun_info.maplength, sun_colormap);
      if ((ssize_t)sun_info.maplength != count)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      sun_colormap = (unsigned char *)RelinquishMagickMemory(sun_colormap);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    image->alpha_trait =
        32 == sun_info.depth ? BlendPixelTrait : UndefinedPixelTrait;
    image->columns = sun_info.width;
    image->rows = sun_info.height;
    if (MagickFalse != image_info->ping) {
      (void)CloseBlob(image);
      return (GetFirstImageInList(image));
    }
    status = SetImageExtent(image, image->columns, image->rows, exception);
    if (MagickFalse == status)
      return (DestroyImageList(image));
    if (sun_info.length !=
            (sun_info.length * sizeof(*sun_data)) / sizeof(*sun_data) ||
        !sun_info.length)
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    number_pixels = (MagickSizeType)image->columns * image->rows;
    if ((RT_ENCODED != sun_info.type) &&
        ((8 * sun_info.length) < (number_pixels * sun_info.depth)))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    bytes_per_line = sun_info.width * sun_info.depth;
    sun_data = (unsigned char *)AcquireQuantumMemory(
        (size_t)MagickMax(sun_info.length, bytes_per_line * sun_info.width),
        sizeof(*sun_data));
    if ((unsigned char *)NULL == sun_data)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    count = (ssize_t)ReadBlob(image, sun_info.length, sun_data);
    if ((ssize_t)sun_info.length != count)
      ThrowReaderException(CorruptImageError, "UnableToReadImageData");
    height = sun_info.height;
    if ((0 == height) || (0 == sun_info.width) || (0 == sun_info.depth) ||
        (sun_info.width != (bytes_per_line / sun_info.depth)))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    bytes_per_line += 15;
    bytes_per_line <<= 1;
    if ((sun_info.width * sun_info.depth + 15) != (bytes_per_line >> 1))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    bytes_per_line >>= 4;
    sun_pixels = (unsigned char *)AcquireQuantumMemory(
        height, bytes_per_line * sizeof(*sun_pixels));
    if ((unsigned char *)NULL == sun_pixels)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (RT_ENCODED == sun_info.type)
      (void)DecodeImage(sun_data, sun_info.length, sun_pixels,
                        bytes_per_line * height);
    else {
      if ((height * bytes_per_line) < sun_info.length)
        ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
      (void)CopyMagickMemory(sun_pixels, sun_data, sun_info.length);
    }
    sun_data = (unsigned char *)RelinquishMagickMemory(sun_data); /*
Convert SUN raster image to pixel packets.
*/
    p = sun_pixels;
    if (1 == sun_info.depth)
      for (y = 0; (ssize_t)image->rows > y; y++) {
        q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == q)
          break;
        for (x = 0; ((ssize_t)image->columns - 7) > x; x += 8) {
          for (bit = 7; 0 <= bit; bit--) {
            SetPixelIndex(image, (Quantum)((*p) & (0x01 << bit) ? 0x00 : 0x01),
                          q);
            q += GetPixelChannels(image);
          }
          p++;
        }
        if (0 != (image->columns % 8)) {
          for (bit = 7; (int)(8 - (image->columns % 8)) <= bit; bit--) {
            SetPixelIndex(image, (Quantum)((*p) & (0x01 << bit) ? 0x00 : 0x01),
                          q);
            q += GetPixelChannels(image);
          }
          p++;
        }
        if (0 != (((image->columns / 8) + (image->columns % 8 ? 1 : 0)) % 2))
          p++;
        if (MagickFalse == SyncAuthenticPixels(image, exception))
          break;
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (MagickFalse == status)
            break;
        }
      }
    else if (PseudoClass == image->storage_class) {
      if (0 == bytes_per_line)
        bytes_per_line = image->columns;
      length = image->rows * (image->columns + image->columns % 2);
      if (((RT_ENCODED == sun_info.type) &&
           ((bytes_per_line * image->rows) < length)) ||
          ((RT_ENCODED != sun_info.type) && (sun_info.length < length)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (y = 0; (ssize_t)image->rows > y; y++) {
        q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == q)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          SetPixelIndex(image, *p++, q);
          q += GetPixelChannels(image);
        }
        if (0 != (image->columns % 2))
          p++;
        if (MagickFalse == SyncAuthenticPixels(image, exception))
          break;
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (MagickFalse == status)
            break;
        }
      }
    } else {
      size_t bytes_per_pixel;
      bytes_per_pixel = 3;
      if (UndefinedPixelTrait != image->alpha_trait)
        bytes_per_pixel++;
      if (0 == bytes_per_line)
        bytes_per_line = bytes_per_pixel * image->columns;
      length = image->rows * (bytes_per_line + bytes_per_line % 2);
      if (((RT_ENCODED == sun_info.type) &&
           ((bytes_per_line * image->rows) < length)) ||
          ((RT_ENCODED != sun_info.type) && (sun_info.length < length)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (y = 0; (ssize_t)image->rows > y; y++) {
        q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == q)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          if (UndefinedPixelTrait != image->alpha_trait)
            SetPixelAlpha(image, ScaleCharToQuantum(*p++), q);
          if (RT_STANDARD == sun_info.type) {
            SetPixelBlue(image, ScaleCharToQuantum(*p++), q);
            SetPixelGreen(image, ScaleCharToQuantum(*p++), q);
            SetPixelRed(image, ScaleCharToQuantum(*p++), q);
          } else {
            SetPixelRed(image, ScaleCharToQuantum(*p++), q);
            SetPixelGreen(image, ScaleCharToQuantum(*p++), q);
            SetPixelBlue(image, ScaleCharToQuantum(*p++), q);
          }
          if (0 != image->colors) {
            SetPixelRed(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelRed(image, q)].red),
                q);
            SetPixelGreen(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelGreen(image, q)].green),
                q);
            SetPixelBlue(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelBlue(image, q)].blue),
                q);
          }
          q += GetPixelChannels(image);
        }
        if (0 != ((bytes_per_pixel * image->columns) % 2))
          p++;
        if (MagickFalse == SyncAuthenticPixels(image, exception))
          break;
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (MagickFalse == status)
            break;
        }
      }
    }
    if (PseudoClass == image->storage_class)
      (void)SyncImage(image, exception);
    sun_pixels = (unsigned char *)RelinquishMagickMemory(sun_pixels);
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
    sun_info.magic = ReadBlobMSBLong(image);
    if (0x59a66a95 == sun_info.magic) { /*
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
  } while (0x59a66a95 == sun_info.magic);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}