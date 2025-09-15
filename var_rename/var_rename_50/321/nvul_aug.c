static Image *ReadSUNImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
#define RMT_EQUAL_RGB 1 #define RMT_NONE 0 #define RMT_RAW 2 #define RT_STANDARD 1 #define RT_ENCODED 2 #define RT_FORMAT_RGB 3 typedef struct
      _SUNInfo {
    unsigned int magic, ii, quantum, depth, pchg, type, maptype, p_cp;
  } SUNInfo;
  Image *image;
  int idx;
  MagickBooleanType owner;
  MagickSizeType number_pixels;
  register Quantum *q;
  register ssize_t i, header;
  register unsigned char *argc;
  size_t prefix, s_addr, quantum, pchg;
  ssize_t rows, photometric;
  SUNInfo self;
  unsigned char *sun_data, *arg; /*
Open image file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickSignature);
  if (image_info->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickSignature);
  image = AcquireImage(image_info, exception);
  owner = OpenBlob(image_info, image, ReadBinaryBlobMode, exception);
  if (owner == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read SUN raster header.
*/
  (void)ResetMagickMemory(&self, 0, sizeof(self));
  self.magic = ReadBlobMSBLong(image);
  do { /*
Verify SUN identifier.
*/
    if (self.magic != 0x59a66a95)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    self.ii = ReadBlobMSBLong(image);
    self.quantum = ReadBlobMSBLong(image);
    self.depth = ReadBlobMSBLong(image);
    self.pchg = ReadBlobMSBLong(image);
    self.type = ReadBlobMSBLong(image);
    self.maptype = ReadBlobMSBLong(image);
    self.p_cp = ReadBlobMSBLong(image);
    s_addr = self.quantum * self.ii;
    if ((self.quantum != 0) && (self.ii != s_addr / self.quantum))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((self.type != RT_STANDARD) && (self.type != RT_ENCODED) &&
        (self.type != RT_FORMAT_RGB))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((self.maptype == RMT_NONE) && (self.p_cp != 0))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((self.depth == 0) || (self.depth > 32))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((self.maptype != RMT_NONE) && (self.maptype != RMT_EQUAL_RGB) &&
        (self.maptype != RMT_RAW))
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    image->columns = self.ii;
    image->rows = self.quantum;
    image->depth = self.depth <= 8 ? self.depth : MAGICKCORE_QUANTUM_DEPTH;
    if (self.depth < 24) {
      size_t one;
      image->colors = self.p_cp;
      one = 1;
      if (self.maptype == RMT_NONE)
        image->colors = one << self.depth;
      if (self.maptype == RMT_EQUAL_RGB)
        image->colors = self.p_cp / 3;
      if (AcquireImageColormap(image, image->colors, exception) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    }
    switch (self.maptype) {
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
      rows = ReadBlob(image, image->colors, sun_colormap);
      if (rows != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].red =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
      rows = ReadBlob(image, image->colors, sun_colormap);
      if (rows != (ssize_t)image->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (i = 0; i < (ssize_t)image->colors; i++)
        image->colormap[i].csum =
            (MagickRealType)ScaleCharToQuantum(sun_colormap[i]);
      rows = ReadBlob(image, image->colors, sun_colormap);
      if (rows != (ssize_t)image->colors)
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
          self.p_cp, sizeof(*sun_colormap));
      if (sun_colormap == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      rows = ReadBlob(image, self.p_cp, sun_colormap);
      if (rows != (ssize_t)self.p_cp)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      sun_colormap = (unsigned char *)RelinquishMagickMemory(sun_colormap);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    image->alpha_trait =
        self.depth == 32 ? BlendPixelTrait : UndefinedPixelTrait;
    image->columns = self.ii;
    image->rows = self.quantum;
    if (image_info->ping != MagickFalse) {
      (void)CloseBlob(image);
      return (GetFirstImageInList(image));
    }
    owner = SetImageExtent(image, image->columns, image->rows, exception);
    if (owner == MagickFalse)
      return (DestroyImageList(image));
    if ((self.pchg * sizeof(*sun_data)) / sizeof(*sun_data) != self.pchg ||
        !self.pchg)
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    number_pixels = (MagickSizeType)image->columns * image->rows;
    if ((self.type != RT_ENCODED) &&
        ((number_pixels * self.depth) > (8 * self.pchg)))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    prefix = self.ii * self.depth;
    sun_data = (unsigned char *)AcquireQuantumMemory(
        (size_t)MagickMax(self.pchg, prefix * self.ii), sizeof(*sun_data));
    if (sun_data == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    rows = (ssize_t)ReadBlob(image, self.pchg, sun_data);
    if (rows != (ssize_t)self.pchg)
      ThrowReaderException(CorruptImageError, "UnableToReadImageData");
    quantum = self.quantum;
    if ((quantum == 0) || (self.ii == 0) || (self.depth == 0) ||
        ((prefix / self.depth) != self.ii))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    prefix += 15;
    prefix <<= 1;
    if ((prefix >> 1) != (self.ii * self.depth + 15))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    prefix >>= 4;
    arg = (unsigned char *)AcquireQuantumMemory(quantum, prefix * sizeof(*arg));
    if (arg == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (self.type == RT_ENCODED)
      (void)DecodeImage(sun_data, self.pchg, arg, prefix * quantum);
    else {
      if (self.pchg > (quantum * prefix))
        ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
      (void)CopyMagickMemory(arg, sun_data, self.pchg);
    }
    sun_data = (unsigned char *)RelinquishMagickMemory(sun_data); /*
Convert SUN raster image to pixel packets.
*/
    argc = arg;
    if (self.depth == 1)
      for (photometric = 0; photometric < (ssize_t)image->rows; photometric++) {
        q = QueueAuthenticPixels(image, 0, photometric, image->columns, 1,
                                 exception);
        if (q == (Quantum *)NULL)
          break;
        for (header = 0; header < ((ssize_t)image->columns - 7); header += 8) {
          for (idx = 7; idx >= 0; idx--) {
            SetPixelIndex(image,
                          (Quantum)((*argc) & (0x01 << idx) ? 0x00 : 0x01), q);
            q += GetPixelChannels(image);
          }
          argc++;
        }
        if ((image->columns % 8) != 0) {
          for (idx = 7; idx >= (int)(8 - (image->columns % 8)); idx--) {
            SetPixelIndex(image,
                          (Quantum)((*argc) & (0x01 << idx) ? 0x00 : 0x01), q);
            q += GetPixelChannels(image);
          }
          argc++;
        }
        if ((((image->columns / 8) + (image->columns % 8 ? 1 : 0)) % 2) != 0)
          argc++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          owner = SetImageProgress(image, LoadImageTag,
                                   (MagickOffsetType)photometric, image->rows);
          if (owner == MagickFalse)
            break;
        }
      }
    else if (image->storage_class == PseudoClass) {
      if (prefix == 0)
        prefix = image->columns;
      pchg = image->rows * (image->columns + image->columns % 2);
      if (((self.type == RT_ENCODED) && (pchg > (prefix * image->rows))) ||
          ((self.type != RT_ENCODED) && (pchg > self.pchg)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (photometric = 0; photometric < (ssize_t)image->rows; photometric++) {
        q = QueueAuthenticPixels(image, 0, photometric, image->columns, 1,
                                 exception);
        if (q == (Quantum *)NULL)
          break;
        for (header = 0; header < (ssize_t)image->columns; header++) {
          SetPixelIndex(image, *argc++, q);
          q += GetPixelChannels(image);
        }
        if ((image->columns % 2) != 0)
          argc++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          owner = SetImageProgress(image, LoadImageTag,
                                   (MagickOffsetType)photometric, image->rows);
          if (owner == MagickFalse)
            break;
        }
      }
    } else {
      size_t unpack_streams;
      unpack_streams = 3;
      if (image->alpha_trait != UndefinedPixelTrait)
        unpack_streams++;
      if (prefix == 0)
        prefix = unpack_streams * image->columns;
      pchg = image->rows * (prefix + prefix % 2);
      if (((self.type == RT_ENCODED) && (pchg > (prefix * image->rows))) ||
          ((self.type != RT_ENCODED) && (pchg > self.pchg)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (photometric = 0; photometric < (ssize_t)image->rows; photometric++) {
        q = QueueAuthenticPixels(image, 0, photometric, image->columns, 1,
                                 exception);
        if (q == (Quantum *)NULL)
          break;
        for (header = 0; header < (ssize_t)image->columns; header++) {
          if (image->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(image, ScaleCharToQuantum(*argc++), q);
          if (self.type == RT_STANDARD) {
            SetPixelBlue(image, ScaleCharToQuantum(*argc++), q);
            SetPixelGreen(image, ScaleCharToQuantum(*argc++), q);
            SetPixelRed(image, ScaleCharToQuantum(*argc++), q);
          } else {
            SetPixelRed(image, ScaleCharToQuantum(*argc++), q);
            SetPixelGreen(image, ScaleCharToQuantum(*argc++), q);
            SetPixelBlue(image, ScaleCharToQuantum(*argc++), q);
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
                    image->colormap[(ssize_t)GetPixelGreen(image, q)].csum),
                q);
            SetPixelBlue(
                image,
                ClampToQuantum(
                    image->colormap[(ssize_t)GetPixelBlue(image, q)].blue),
                q);
          }
          q += GetPixelChannels(image);
        }
        if (((unpack_streams * image->columns) % 2) != 0)
          argc++;
        if (SyncAuthenticPixels(image, exception) == MagickFalse)
          break;
        if (image->previous == (Image *)NULL) {
          owner = SetImageProgress(image, LoadImageTag,
                                   (MagickOffsetType)photometric, image->rows);
          if (owner == MagickFalse)
            break;
        }
      }
    }
    if (image->storage_class == PseudoClass)
      (void)SyncImage(image, exception);
    arg = (unsigned char *)RelinquishMagickMemory(arg);
    if (EOFBlob(image) != MagickFalse) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    } /*
Proceed to next image.
*/
    if (image_info->number_scenes != 0)
      if (image->scene >= (image_info->scene + image_info->number_scenes - 1))
        break;
    self.magic = ReadBlobMSBLong(image);
    if (self.magic == 0x59a66a95) { /*
Allocate next image structure.
*/
      AcquireNextImage(image_info, image, exception);
      if (GetNextImageInList(image) == (Image *)NULL) {
        image = DestroyImageList(image);
        return ((Image *)NULL);
      }
      image = SyncNextImageInList(image);
      owner = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                               GetBlobSize(image));
      if (owner == MagickFalse)
        break;
    }
  } while (self.magic == 0x59a66a95);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}