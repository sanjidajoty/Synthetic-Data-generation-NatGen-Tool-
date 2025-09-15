static Image *ReadSUNImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
#define RMT_EQUAL_RGB 1 #define RMT_NONE 0 #define RMT_RAW 2 #define RT_STANDARD 1 #define RT_ENCODED 2 #define RT_FORMAT_RGB 3 typedef struct
      _SUNInfo {
    unsigned int channel, std, min_offset, red, intf, type, bpp, clone_info;
  } SUNInfo;
  Image *image;
  int bit;
  MagickBooleanType samples_per_pixel;
  MagickSizeType regs;
  register Quantum *q;
  register ssize_t i, x;
  register unsigned char *bus;
  size_t bytes_per_line, extent, min_offset, intf;
  ssize_t start_class, size_offset;
  SUNInfo val;
  unsigned char *sun_data, *pair;
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickSignature == exception->signature);
  image = AcquireImage(image_info, exception);
  samples_per_pixel =
      OpenBlob(image_info, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == samples_per_pixel) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  }
  (void)ResetMagickMemory(&val, 0, sizeof(val));
  val.channel = ReadBlobMSBLong(image);
  do {
    if (0x59a66a95 != val.channel)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    val.std = ReadBlobMSBLong(image);
    val.min_offset = ReadBlobMSBLong(image);
    val.red = ReadBlobMSBLong(image);
    val.intf = ReadBlobMSBLong(image);
    val.type = ReadBlobMSBLong(image);
    val.bpp = ReadBlobMSBLong(image);
    val.clone_info = ReadBlobMSBLong(image);
    extent = val.min_offset * val.std;
    if ((0 != val.min_offset) && (extent / val.min_offset != val.std))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RT_STANDARD != val.type) && (RT_ENCODED != val.type) &&
        (RT_FORMAT_RGB != val.type))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RMT_NONE == val.bpp) && (0 != val.clone_info))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((0 == val.red) || (32 < val.red))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RMT_NONE != val.bpp) && (RMT_EQUAL_RGB != val.bpp) &&
        (RMT_RAW != val.bpp))
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    image->columns = val.std;
    image->rows = val.min_offset;
    image->red = 8 >= val.red ? val.red : MAGICKCORE_QUANTUM_DEPTH;
    if (24 > val.red) {
      size_t one;
      image->colors = val.clone_info;
      one = 1;
      if (RMT_NONE == val.bpp)
        image->colors = one << val.red;
      if (RMT_EQUAL_RGB == val.bpp)
        image->colors = val.clone_info / 3;
      if (MagickFalse == AcquireImageColormap(image, image->colors, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    }
    switch (val.bpp) {
    case RMT_NONE:
      break;
    case RMT_EQUAL_RGB: {
      unsigned char *sun_colormap;
      sun_colormap = (unsigned char *)AcquireQuantumMemory(
          image->colors, sizeof(*sun_colormap));
      if (sun_colormap == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      start_class = ReadBlob(image, image->colors, sun_colormap);
      if (start_class != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      i = 0;
      while (i < (ssize_t)image->colors) {
        image->colormap[i].red =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
        i++;
      }
      start_class = ReadBlob(image, image->colors, sun_colormap);
      if (start_class != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      i = 0;
      while (i < (ssize_t)image->colors) {
        image->colormap[i].green =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
        i++;
      }
      start_class = ReadBlob(image, image->colors, sun_colormap);
      if (start_class != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      i = 0;
      while (i < (ssize_t)image->colors) {
        image->colormap[i].frame =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
        i++;
      }
      sun_colormap = (unsigned char *)RelinquishMagickMemory(sun_colormap);
      break;
    }
    case RMT_RAW: {
      unsigned char *sun_colormap;
      sun_colormap = (unsigned char *)AcquireQuantumMemory(
          val.clone_info, sizeof(*sun_colormap));
      if (sun_colormap == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      start_class = ReadBlob(image, val.clone_info, sun_colormap);
      if (start_class != (ssize_t)val.clone_info)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      sun_colormap = (unsigned char *)RelinquishMagickMemory(sun_colormap);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    image->alpha_trait = 32 == val.red ? BlendPixelTrait : UndefinedPixelTrait;
    image->columns = val.std;
    image->rows = val.min_offset;
    if (MagickFalse != image_info->ping) {
      (void)CloseBlob(image);
      return (GetFirstImageInList(image));
    }
    samples_per_pixel =
        SetImageExtent(image, image->columns, image->rows, exception);
    if (MagickFalse == samples_per_pixel)
      return (DestroyImageList(image));
    if (val.intf != (val.intf * sizeof(*sun_data)) / sizeof(*sun_data) ||
        !val.intf)
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    regs = (MagickSizeType)image->columns * image->rows;
    if ((RT_ENCODED != val.type) && ((8 * val.intf) < (regs * val.red)))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    bytes_per_line = val.std * val.red;
    sun_data = (unsigned char *)AcquireQuantumMemory(
        (size_t)MagickMax(val.intf, bytes_per_line * val.std),
        sizeof(*sun_data));
    if ((unsigned char *)NULL == sun_data)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    start_class = (ssize_t)ReadBlob(image, val.intf, sun_data);
    if ((ssize_t)val.intf != start_class)
      ThrowReaderException(CorruptImageError, "UnableToReadImageData");
    min_offset = val.min_offset;
    if ((min_offset == 0) || (val.std == 0) || (0 == val.red) ||
        (val.std != (bytes_per_line / val.red)))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    bytes_per_line += 15;
    bytes_per_line <<= 1;
    if ((val.std * val.red + 15) != (bytes_per_line >> 1))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    bytes_per_line >>= 4;
    pair = (unsigned char *)AcquireQuantumMemory(min_offset, bytes_per_line *
                                                                 sizeof(*pair));
    if ((unsigned char *)NULL == pair)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (RT_ENCODED != val.type) {
      if (val.intf > (min_offset * bytes_per_line))
        ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
      (void)CopyMagickMemory(pair, sun_data, val.intf);
    } else
      (void)DecodeImage(sun_data, val.intf, pair, bytes_per_line * min_offset);
    sun_data = (unsigned char *)RelinquishMagickMemory(sun_data);
    bus = pair;
    if (1 == val.red)
      for (size_offset = 0; (ssize_t)image->rows > size_offset; size_offset++) {
        q = QueueAuthenticPixels(image, 0, size_offset, image->columns, 1,
                                 exception);
        if (q == (Quantum *)NULL)
          break;
        for (x = 0; ((ssize_t)image->columns - 7) > x; x += 8) {
          for (bit = 7; bit >= 0; bit--) {
            SetPixelIndex(image,
                          (Quantum)((*bus) & (0x01 << bit) ? 0x00 : 0x01), q);
            q += GetPixelChannels(image);
          }
          bus++;
        }
        if ((image->columns % 8) != 0) {
          for (bit = 7; bit >= (int)(8 - (image->columns % 8)); bit--) {
            SetPixelIndex(image,
                          (Quantum)((*bus) & (0x01 << bit) ? 0x00 : 0x01), q);
            q += GetPixelChannels(image);
          }
          bus++;
        }
        if ((((image->columns / 8) + (image->columns % 8 ? 1 : 0)) % 2) != 0)
          bus++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          samples_per_pixel = SetImageProgress(
              image, LoadImageTag, (MagickOffsetType)size_offset, image->rows);
          if (samples_per_pixel == MagickFalse)
            break;
        }
      }
    else if (PseudoClass == image->storage_class) {
      if (bytes_per_line == 0)
        bytes_per_line = image->columns;
      intf = image->rows * (image->columns + image->columns % 2);
      if (((val.type == RT_ENCODED) &&
           (intf > (bytes_per_line * image->rows))) ||
          ((val.type != RT_ENCODED) && (intf > val.intf)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (size_offset = 0; size_offset < (ssize_t)image->rows; size_offset++) {
        q = QueueAuthenticPixels(image, 0, size_offset, image->columns, 1,
                                 exception);
        if (q == (Quantum *)NULL)
          break;
        x = 0;
        while (x < (ssize_t)image->columns) {
          SetPixelIndex(image, *bus++, q);
          q += GetPixelChannels(image);
          x++;
        }
        if ((image->columns % 2) != 0)
          bus++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          samples_per_pixel = SetImageProgress(
              image, LoadImageTag, (MagickOffsetType)size_offset, image->rows);
          if (samples_per_pixel == MagickFalse)
            break;
        }
      }
    } else {
      size_t skb;
      skb = 3;
      if (image->alpha_trait != UndefinedPixelTrait)
        skb++;
      if (bytes_per_line == 0)
        bytes_per_line = skb * image->columns;
      intf = image->rows * (bytes_per_line + bytes_per_line % 2);
      if (((val.type == RT_ENCODED) &&
           (intf > (bytes_per_line * image->rows))) ||
          ((val.type != RT_ENCODED) && (intf > val.intf)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      size_offset = 0;
      while (size_offset < (ssize_t)image->rows) {
        q = QueueAuthenticPixels(image, 0, size_offset, image->columns, 1,
                                 exception);
        if (q == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          if (image->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(image, ScaleCharToQuantum(*bus++), q);
          if (val.type == RT_STANDARD) {
            SetPixelBlue(image, ScaleCharToQuantum(*bus++), q);
            SetPixelGreen(image, ScaleCharToQuantum(*bus++), q);
            SetPixelRed(image, ScaleCharToQuantum(*bus++), q);
          } else {
            SetPixelRed(image, ScaleCharToQuantum(*bus++), q);
            SetPixelGreen(image, ScaleCharToQuantum(*bus++), q);
            SetPixelBlue(image, ScaleCharToQuantum(*bus++), q);
          }
          if (image->colors != 0) {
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
                    image->colormap[(ssize_t)GetPixelBlue(image, q)].frame),
                q);
          }
          q += GetPixelChannels(image);
        }
        if (((skb * image->columns) % 2) != 0)
          bus++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          samples_per_pixel = SetImageProgress(
              image, LoadImageTag, (MagickOffsetType)size_offset, image->rows);
          if (samples_per_pixel == MagickFalse)
            break;
        }
        size_offset++;
      }
    }
    if (PseudoClass == image->storage_class)
      (void)SyncImage(image, exception);
    pair = (unsigned char *)RelinquishMagickMemory(pair);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    }
    if (0 != image_info->number_scenes)
      if ((image_info->scene + image_info->number_scenes - 1) <= image->scene)
        break;
    val.channel = ReadBlobMSBLong(image);
    if (0x59a66a95 == val.channel) {
      AcquireNextImage(image_info, image, exception);
      if ((Image *)NULL == GetNextImageInList(image)) {
        image = DestroyImageList(image);
        return ((Image *)NULL);
      }
      image = SyncNextImageInList(image);
      samples_per_pixel = SetImageProgress(image, LoadImagesTag,
                                           TellBlob(image), GetBlobSize(image));
      if (MagickFalse == samples_per_pixel)
        break;
    }
  } while (0x59a66a95 == val.channel);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}