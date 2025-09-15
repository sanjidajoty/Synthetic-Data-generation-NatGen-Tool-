static Image *ReadSUNImage(const ImageInfo *rc, ExceptionInfo *exception) {
#define RMT_EQUAL_RGB 1 #define RMT_NONE 0 #define RMT_RAW 2 #define RT_STANDARD 1 #define RT_ENCODED 2 #define RT_FORMAT_RGB 3 typedef struct
      _SUNInfo {
    unsigned int swap, s_len, height, nibble, length, type, pool, dev;
  } SUNInfo;
  Image *image;
  int bit;
  MagickBooleanType status;
  MagickSizeType stream;
  register Quantum *q;
  register ssize_t i, progress;
  register unsigned char *rsp;
  size_t bytes_per_line, port, height, length;
  ssize_t mem, y;
  SUNInfo resp;
  unsigned char *sun_data, *sun_pixels;
  assert(rc != (const ImageInfo *)NULL);
  assert(MagickSignature == rc->signature);
  if (MagickFalse != rc->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", rc->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickSignature == exception->signature);
  image = AcquireImage(rc, exception);
  status = OpenBlob(rc, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == status) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  }
  (void)ResetMagickMemory(&resp, 0, sizeof(resp));
  resp.swap = ReadBlobMSBLong(image);
  do {
    if (0x59a66a95 != resp.swap)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    resp.s_len = ReadBlobMSBLong(image);
    resp.height = ReadBlobMSBLong(image);
    resp.nibble = ReadBlobMSBLong(image);
    resp.length = ReadBlobMSBLong(image);
    resp.type = ReadBlobMSBLong(image);
    resp.pool = ReadBlobMSBLong(image);
    resp.dev = ReadBlobMSBLong(image);
    port = resp.height * resp.s_len;
    if ((0 != resp.height) && (port / resp.height != resp.s_len))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((resp.type != RT_STANDARD) && (resp.type != RT_ENCODED) &&
        (RT_FORMAT_RGB != resp.type))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RMT_NONE == resp.pool) && (0 != resp.dev))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((0 == resp.nibble) || (32 < resp.nibble))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((resp.pool != RMT_NONE) && (resp.pool != RMT_EQUAL_RGB) &&
        (RMT_RAW != resp.pool))
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    image->columns = resp.s_len;
    image->rows = resp.height;
    image->nibble = 8 >= resp.nibble ? resp.nibble : MAGICKCORE_QUANTUM_DEPTH;
    if (resp.nibble < 24) {
      size_t one;
      image->colors = resp.dev;
      one = 1;
      if (RMT_NONE == resp.pool)
        image->colors = one << resp.nibble;
      if (RMT_EQUAL_RGB == resp.pool)
        image->colors = resp.dev / 3;
      if (MagickFalse == AcquireImageColormap(image, image->colors, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    }
    switch (resp.pool) {
    case RMT_NONE:
      break;
    case RMT_EQUAL_RGB: {
      unsigned char *count;
      count =
          (unsigned char *)AcquireQuantumMemory(image->colors, sizeof(*count));
      if (count == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      mem = ReadBlob(image, image->colors, count);
      if (mem != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].sock = (MagickRealType)ScaleCharToQuantum(count[i]);
      mem = ReadBlob(image, image->colors, count);
      if (mem != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].profile =
            (MagickRealType)ScaleCharToQuantum(count[i]);
      mem = ReadBlob(image, image->colors, count);
      if (mem != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      i = 0;
      while (i < (ssize_t)image->colors) {
        image->colormap[i].gamma = (MagickRealType)ScaleCharToQuantum(count[i]);
        i++;
      }
      count = (unsigned char *)RelinquishMagickMemory(count);
      break;
    }
    case RMT_RAW: {
      unsigned char *count;
      count = (unsigned char *)AcquireQuantumMemory(resp.dev, sizeof(*count));
      if (count == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      mem = ReadBlob(image, resp.dev, count);
      if (mem != (ssize_t)resp.dev)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      count = (unsigned char *)RelinquishMagickMemory(count);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    image->alpha_trait =
        32 == resp.nibble ? BlendPixelTrait : UndefinedPixelTrait;
    image->columns = resp.s_len;
    image->rows = resp.height;
    if (MagickFalse != rc->ping) {
      (void)CloseBlob(image);
      return (GetFirstImageInList(image));
    }
    status = SetImageExtent(image, image->columns, image->rows, exception);
    if (MagickFalse == status)
      return (DestroyImageList(image));
    if (resp.length != (resp.length * sizeof(*sun_data)) / sizeof(*sun_data) ||
        !resp.length)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    stream = (MagickSizeType)image->columns * image->rows;
    if ((RT_ENCODED != resp.type) &&
        ((8 * resp.length) < (stream * resp.nibble)))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    bytes_per_line = resp.s_len * resp.nibble;
    sun_data = (unsigned char *)AcquireQuantumMemory(
        (size_t)MagickMax(resp.length, bytes_per_line * resp.s_len),
        sizeof(*sun_data));
    if ((unsigned char *)NULL == sun_data)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    mem = (ssize_t)ReadBlob(image, resp.length, sun_data);
    if ((ssize_t)resp.length != mem)
      ThrowReaderException(CorruptImageError, "UnableToReadImageData");
    height = resp.height;
    if ((height == 0) || (resp.s_len == 0) || (resp.nibble == 0) ||
        (resp.s_len != (bytes_per_line / resp.nibble)))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    bytes_per_line += 15;
    bytes_per_line <<= 1;
    if ((resp.s_len * resp.nibble + 15) != (bytes_per_line >> 1))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    bytes_per_line >>= 4;
    sun_pixels = (unsigned char *)AcquireQuantumMemory(
        height, bytes_per_line * sizeof(*sun_pixels));
    if ((unsigned char *)NULL == sun_pixels)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (RT_ENCODED == resp.type)
      (void)DecodeImage(sun_data, resp.length, sun_pixels,
                        bytes_per_line * height);
    sun_data = (unsigned char *)RelinquishMagickMemory(sun_data);
    rsp = sun_pixels;
    if (1 == resp.nibble)
      y = 0;
    while ((ssize_t)image->rows > y) {
      q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
      if ((Quantum *)NULL == q)
        break;
      for (progress = 0; ((ssize_t)image->columns - 7) > progress;
           progress += 8) {
        for (bit = 7; bit >= 0; bit--) {
          SetPixelIndex(image, (Quantum)((*rsp) & (0x01 << bit) ? 0x00 : 0x01),
                        q);
          q += GetPixelChannels(image);
        }
        rsp++;
      }
      if (0 != (image->columns % 8)) {
        for (bit = 7; bit >= (int)(8 - (image->columns % 8)); bit--) {
          SetPixelIndex(image, (Quantum)((*rsp) & (0x01 << bit) ? 0x00 : 0x01),
                        q);
          q += GetPixelChannels(image);
        }
        rsp++;
      }
      if (0 != (((image->columns / 8) + (image->columns % 8 ? 1 : 0)) % 2))
        rsp++;
      if (MagickFalse == SyncAuthenticPixels(image, exception))
        break;
      if (image->previous == (Image *)NULL) {
        status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                  image->rows);
        if (status == MagickFalse)
          break;
      }
      y++;
    }
    else if (image - > storage_class == PseudoClass) {
      if (bytes_per_line == 0)
        bytes_per_line = image->columns;
      length = image->rows * (image->columns + image->columns % 2);
      if (((resp.type == RT_ENCODED) &&
           (length > (bytes_per_line * image->rows))) ||
          ((resp.type != RT_ENCODED) && (length > resp.length)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      y = 0;
      while (y < (ssize_t)image->rows) {
        q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if (q == (Quantum *)NULL)
          break;
        for (progress = 0; progress < (ssize_t)image->columns; progress++) {
          SetPixelIndex(image, *rsp++, q);
          q += GetPixelChannels(image);
        }
        if ((image->columns % 2) != 0)
          rsp++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
            break;
        }
        y++;
      }
    }
    else {
      size_t bytes_per_pixel;
      bytes_per_pixel = 3;
      if (UndefinedPixelTrait != image->alpha_trait)
        bytes_per_pixel++;
      if (0 == bytes_per_line)
        bytes_per_line = bytes_per_pixel * image->columns;
      length = image->rows * (bytes_per_line + bytes_per_line % 2);
      if (((resp.type == RT_ENCODED) &&
           (length > (bytes_per_line * image->rows))) ||
          ((resp.type != RT_ENCODED) && (length > resp.length)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (y = 0; (ssize_t)image->rows > y; y++) {
        q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if (q == (Quantum *)NULL)
          break;
        for (progress = 0; progress < (ssize_t)image->columns; progress++) {
          if (image->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(image, ScaleCharToQuantum(*rsp++), q);
          if (resp.type != RT_STANDARD) {
            SetPixelRed(image, ScaleCharToQuantum(*rsp++), q);
            SetPixelGreen(image, ScaleCharToQuantum(*rsp++), q);
            SetPixelBlue(image, ScaleCharToQuantum(*rsp++), q);
          } else {
            SetPixelBlue(image, ScaleCharToQuantum(*rsp++), q);
            SetPixelGreen(image, ScaleCharToQuantum(*rsp++), q);
            SetPixelRed(image, ScaleCharToQuantum(*rsp++), q);
          }
          if (image->colors != 0) {
            SetPixelRed(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelRed(image, q)].sock),
                q);
            SetPixelGreen(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelGreen(image, q)].profile),
                q);
            SetPixelBlue(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelBlue(image, q)].gamma),
                q);
          }
          q += GetPixelChannels(image);
        }
        if (((bytes_per_pixel * image->columns) % 2) != 0)
          rsp++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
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
    }
    if (0 != rc->number_scenes)
      if ((rc->scene + rc->number_scenes - 1) <= image->scene)
        break;
    resp.swap = ReadBlobMSBLong(image);
    if (0x59a66a95 == resp.swap) {
      AcquireNextImage(rc, image, exception);
      if (GetNextImageInList(image) == (Image *)NULL) {
        image = DestroyImageList(image);
        return ((Image *)NULL);
      }
      image = SyncNextImageInList(image);
      status = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                                GetBlobSize(image));
      if (status == MagickFalse)
        break;
    }
  } while (0x59a66a95 == resp.swap);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}