static Image *ReadSUNImage(const ImageInfo *quantum_info,
                           ExceptionInfo *exception) {
#define RMT_EQUAL_RGB 1 #define RMT_NONE 0 #define RMT_RAW 2 #define RT_STANDARD 1 #define RT_ENCODED 2 #define RT_FORMAT_RGB 3 typedef struct
      _SUNInfo {
    unsigned int pixels, width, sdb_verdef, depth, dir, green_primary, rs,
        stream;
  } SUNInfo;
  Image *image;
  int namelen;
  MagickBooleanType ptr;
  MagickSizeType number_pixels;
  register Quantum *map;
  register ssize_t i, x;
  register unsigned char *compression;
  size_t col, offs, sdb_verdef, dir;
  ssize_t next_in, y;
  SUNInfo compno;
  unsigned char *sun_data, *sun_pixels; /*
Open image file.
*/
  assert(quantum_info != (const ImageInfo *)NULL);
  assert(quantum_info->signature == MagickSignature);
  if (quantum_info->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         quantum_info->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickSignature);
  image = AcquireImage(quantum_info, exception);
  ptr = OpenBlob(quantum_info, image, ReadBinaryBlobMode, exception);
  if (ptr == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read SUN raster header.
*/
  (void)ResetMagickMemory(&compno, 0, sizeof(compno));
  compno.pixels = ReadBlobMSBLong(image);
  do { /*
Verify SUN identifier.
*/
    if (compno.pixels != 0x59a66a95)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    compno.width = ReadBlobMSBLong(image);
    compno.sdb_verdef = ReadBlobMSBLong(image);
    compno.depth = ReadBlobMSBLong(image);
    compno.dir = ReadBlobMSBLong(image);
    compno.green_primary = ReadBlobMSBLong(image);
    compno.rs = ReadBlobMSBLong(image);
    compno.stream = ReadBlobMSBLong(image);
    offs = compno.sdb_verdef * compno.width;
    if ((compno.sdb_verdef != 0) && (compno.width != offs / compno.sdb_verdef))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((compno.green_primary != RT_STANDARD) &&
        (compno.green_primary != RT_ENCODED) &&
        (compno.green_primary != RT_FORMAT_RGB))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((compno.rs == RMT_NONE) && (compno.stream != 0))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((compno.depth == 0) || (compno.depth > 32))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((compno.rs != RMT_NONE) && (compno.rs != RMT_EQUAL_RGB) &&
        (compno.rs != RMT_RAW))
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    image->columns = compno.width;
    image->rows = compno.sdb_verdef;
    image->depth = compno.depth <= 8 ? compno.depth : MAGICKCORE_QUANTUM_DEPTH;
    if (compno.depth < 24) {
      size_t d;
      image->colors = compno.stream;
      d = 1;
      if (compno.rs == RMT_NONE)
        image->colors = d << compno.depth;
      if (compno.rs == RMT_EQUAL_RGB)
        image->colors = compno.stream / 3;
      if (AcquireImageColormap(image, image->colors, exception) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    }
    switch (compno.rs) {
    case RMT_NONE:
      break;
    case RMT_EQUAL_RGB: {
      unsigned char *sun_colormap; /*
Read SUN raster colormap.
*/
      sun_colormap = (unsigned char *)AcquireQuantumMemory(
          image->colors, sizeof(*sun_colormap));
      if (sun_colormap == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      next_in = ReadBlob(image, image->colors, sun_colormap);
      if (next_in != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].red =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
      next_in = ReadBlob(image, image->colors, sun_colormap);
      if (next_in != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].green =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
      next_in = ReadBlob(image, image->colors, sun_colormap);
      if (next_in != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; i < (ssize_t)image->colors; i++)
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
          compno.stream, sizeof(*sun_colormap));
      if (sun_colormap == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      next_in = ReadBlob(image, compno.stream, sun_colormap);
      if (next_in != (ssize_t)compno.stream)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      sun_colormap = (unsigned char *)RelinquishMagickMemory(sun_colormap);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    image->alpha_trait =
        compno.depth == 32 ? BlendPixelTrait : UndefinedPixelTrait;
    image->columns = compno.width;
    image->rows = compno.sdb_verdef;
    if (quantum_info->ping != MagickFalse) {
      (void)CloseBlob(image);
      return (GetFirstImageInList(image));
    }
    ptr = SetImageExtent(image, image->columns, image->rows, exception);
    if (ptr == MagickFalse)
      return (DestroyImageList(image));
    if ((compno.dir * sizeof(*sun_data)) / sizeof(*sun_data) != compno.dir ||
        !compno.dir)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    number_pixels = (MagickSizeType)image->columns * image->rows;
    if ((compno.green_primary != RT_ENCODED) &&
        ((number_pixels * compno.depth) > (8 * compno.dir)))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    col = compno.width * compno.depth;
    sun_data = (unsigned char *)AcquireQuantumMemory(
        (size_t)MagickMax(compno.dir, col * compno.width), sizeof(*sun_data));
    if (sun_data == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    next_in = (ssize_t)ReadBlob(image, compno.dir, sun_data);
    if (next_in != (ssize_t)compno.dir)
      ThrowReaderException(CorruptImageError, "UnableToReadImageData");
    sdb_verdef = compno.sdb_verdef;
    if ((sdb_verdef == 0) || (compno.width == 0) || (compno.depth == 0) ||
        ((col / compno.depth) != compno.width))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    col += 15;
    col <<= 1;
    if ((col >> 1) != (compno.width * compno.depth + 15))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    col >>= 4;
    sun_pixels = (unsigned char *)AcquireQuantumMemory(
        sdb_verdef, col * sizeof(*sun_pixels));
    if (sun_pixels == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (compno.green_primary == RT_ENCODED)
      (void)DecodeImage(sun_data, compno.dir, sun_pixels, col * sdb_verdef);
    sun_data = (unsigned char *)RelinquishMagickMemory(sun_data); /*
Convert SUN raster image to pixel packets.
*/
    compression = sun_pixels;
    if (compno.depth == 1)
      for (y = 0; y < (ssize_t)image->rows; y++) {
        map = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if (map == (Quantum *)NULL)
          break;
        for (x = 0; x < ((ssize_t)image->columns - 7); x += 8) {
          for (namelen = 7; namelen >= 0; namelen--) {
            SetPixelIndex(
                image,
                (Quantum)((*compression) & (0x01 << namelen) ? 0x00 : 0x01),
                map);
            map += GetPixelChannels(image);
          }
          compression++;
        }
        if ((image->columns % 8) != 0) {
          for (namelen = 7; namelen >= (int)(8 - (image->columns % 8));
               namelen--) {
            SetPixelIndex(
                image,
                (Quantum)((*compression) & (0x01 << namelen) ? 0x00 : 0x01),
                map);
            map += GetPixelChannels(image);
          }
          compression++;
        }
        if ((((image->columns / 8) + (image->columns % 8 ? 1 : 0)) % 2) != 0)
          compression++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          ptr = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                 image->rows);
          if (ptr == MagickFalse)
            break;
        }
      }
    else if (image->storage_class == PseudoClass) {
      if (col == 0)
        col = image->columns;
      dir = image->rows * (image->columns + image->columns % 2);
      if (((compno.green_primary == RT_ENCODED) &&
           (dir > (col * image->rows))) ||
          ((compno.green_primary != RT_ENCODED) && (dir > compno.dir)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (y = 0; y < (ssize_t)image->rows; y++) {
        map = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if (map == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          SetPixelIndex(image, *compression++, map);
          map += GetPixelChannels(image);
        }
        if ((image->columns % 2) != 0)
          compression++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          ptr = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                 image->rows);
          if (ptr == MagickFalse)
            break;
        }
      }
    } else {
      size_t bytes_per_pixel;
      bytes_per_pixel = 3;
      if (image->alpha_trait != UndefinedPixelTrait)
        bytes_per_pixel++;
      if (col == 0)
        col = bytes_per_pixel * image->columns;
      dir = image->rows * (col + col % 2);
      if (((compno.green_primary == RT_ENCODED) &&
           (dir > (col * image->rows))) ||
          ((compno.green_primary != RT_ENCODED) && (dir > compno.dir)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (y = 0; y < (ssize_t)image->rows; y++) {
        map = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if (map == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          if (image->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(image, ScaleCharToQuantum(*compression++), map);
          if (compno.green_primary == RT_STANDARD) {
            SetPixelBlue(image, ScaleCharToQuantum(*compression++), map);
            SetPixelGreen(image, ScaleCharToQuantum(*compression++), map);
            SetPixelRed(image, ScaleCharToQuantum(*compression++), map);
          } else {
            SetPixelRed(image, ScaleCharToQuantum(*compression++), map);
            SetPixelGreen(image, ScaleCharToQuantum(*compression++), map);
            SetPixelBlue(image, ScaleCharToQuantum(*compression++), map);
          }
          if (image->colors != 0) {
            SetPixelRed(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelRed(image, map)].red),
                map);
            SetPixelGreen(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelGreen(image, map)].green),
                map);
            SetPixelBlue(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelBlue(image, map)].blue),
                map);
          }
          map += GetPixelChannels(image);
        }
        if (((bytes_per_pixel * image->columns) % 2) != 0)
          compression++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          ptr = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                 image->rows);
          if (ptr == MagickFalse)
            break;
        }
      }
    }
    if (image->storage_class == PseudoClass)
      (void)SyncImage(image, exception);
    sun_pixels = (unsigned char *)RelinquishMagickMemory(sun_pixels);
    if (EOFBlob(image) != MagickFalse) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    } /*
Proceed to next image.
*/
    if (quantum_info->number_scenes != 0)
      if (image->scene >=
          (quantum_info->scene + quantum_info->number_scenes - 1))
        break;
    compno.pixels = ReadBlobMSBLong(image);
    if (compno.pixels == 0x59a66a95) { /*
Allocate next image structure.
*/
      AcquireNextImage(quantum_info, image, exception);
      if (GetNextImageInList(image) == (Image *)NULL) {
        image = DestroyImageList(image);
        return ((Image *)NULL);
      }
      image = SyncNextImageInList(image);
      ptr = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                             GetBlobSize(image));
      if (ptr == MagickFalse)
        break;
    }
  } while (compno.pixels == 0x59a66a95);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}