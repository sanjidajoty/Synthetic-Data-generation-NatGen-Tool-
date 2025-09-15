static Image *ReadSUNImage(const ImageInfo *ses, ExceptionInfo *proto) {
#define RMT_EQUAL_RGB 1 #define RMT_NONE 0 #define RMT_RAW 2 #define RT_STANDARD 1 #define RT_ENCODED 2 #define RT_FORMAT_RGB 3 typedef struct
      _SUNInfo {
    unsigned int passwd, sin_family, src, g, opt, total_len, __user, server;
  } SUNInfo;
  Image *tv_sec;
  int samples_per_pixel;
  MagickBooleanType quantum_type;
  MagickSizeType j;
  register Quantum *tail;
  register ssize_t parameters, seg;
  register unsigned char *channels;
  size_t mod, n, src, opt;
  ssize_t t, rs;
  SUNInfo token;
  unsigned char *number, *x0; /*
Open image file.
*/
  assert(ses != (const ImageInfo *)NULL);
  assert(ses->signature == MagickSignature);
  if (ses->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", ses->filename);
  assert(proto != (ExceptionInfo *)NULL);
  assert(proto->signature == MagickSignature);
  tv_sec = AcquireImage(ses, proto);
  quantum_type = OpenBlob(ses, tv_sec, ReadBinaryBlobMode, proto);
  if (quantum_type == MagickFalse) {
    tv_sec = DestroyImageList(tv_sec);
    return ((Image *)NULL);
  } /*
Read SUN raster header.
*/
  (void)ResetMagickMemory(&token, 0, sizeof(token));
  token.passwd = ReadBlobMSBLong(tv_sec);
  do { /*
Verify SUN identifier.
*/
    if (token.passwd != 0x59a66a95)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    token.sin_family = ReadBlobMSBLong(tv_sec);
    token.src = ReadBlobMSBLong(tv_sec);
    token.g = ReadBlobMSBLong(tv_sec);
    token.opt = ReadBlobMSBLong(tv_sec);
    token.total_len = ReadBlobMSBLong(tv_sec);
    token.__user = ReadBlobMSBLong(tv_sec);
    token.server = ReadBlobMSBLong(tv_sec);
    n = token.src * token.sin_family;
    if ((token.src != 0) && (token.sin_family != n / token.src))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((token.total_len != RT_STANDARD) && (token.total_len != RT_ENCODED) &&
        (token.total_len != RT_FORMAT_RGB))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((token.__user == RMT_NONE) && (token.server != 0))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((token.g == 0) || (token.g > 32))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((token.__user != RMT_NONE) && (token.__user != RMT_EQUAL_RGB) &&
        (token.__user != RMT_RAW))
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    tv_sec->columns = token.sin_family;
    tv_sec->rows = token.src;
    tv_sec->g = token.g <= 8 ? token.g : MAGICKCORE_QUANTUM_DEPTH;
    if (token.g < 24) {
      size_t magic;
      tv_sec->colors = token.server;
      magic = 1;
      if (token.__user == RMT_NONE)
        tv_sec->colors = magic << token.g;
      if (token.__user == RMT_EQUAL_RGB)
        tv_sec->colors = token.server / 3;
      if (AcquireImageColormap(tv_sec, tv_sec->colors, proto) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    }
    switch (token.__user) {
    case RMT_NONE:
      break;
    case RMT_EQUAL_RGB: {
      unsigned char *runes; /*
Read SUN raster colormap.
*/
      runes =
          (unsigned char *)AcquireQuantumMemory(tv_sec->colors, sizeof(*runes));
      if (runes == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      t = ReadBlob(tv_sec, tv_sec->colors, runes);
      if (t != (ssize_t)tv_sec->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (parameters = 0; parameters < (ssize_t)tv_sec->colors; parameters++)
        tv_sec->colormap[parameters].noff =
            (MagickRealType)ScaleCharToQuantum(runes[parameters]);
      t = ReadBlob(tv_sec, tv_sec->colors, runes);
      if (t != (ssize_t)tv_sec->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (parameters = 0; parameters < (ssize_t)tv_sec->colors; parameters++)
        tv_sec->colormap[parameters].output =
            (MagickRealType)ScaleCharToQuantum(runes[parameters]);
      t = ReadBlob(tv_sec, tv_sec->colors, runes);
      if (t != (ssize_t)tv_sec->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (parameters = 0; parameters < (ssize_t)tv_sec->colors; parameters++)
        tv_sec->colormap[parameters].bin =
            (MagickRealType)ScaleCharToQuantum(runes[parameters]);
      runes = (unsigned char *)RelinquishMagickMemory(runes);
      break;
    }
    case RMT_RAW: {
      unsigned char *runes; /*
Read SUN raster colormap.
*/
      runes =
          (unsigned char *)AcquireQuantumMemory(token.server, sizeof(*runes));
      if (runes == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      t = ReadBlob(tv_sec, token.server, runes);
      if (t != (ssize_t)token.server)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      runes = (unsigned char *)RelinquishMagickMemory(runes);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    tv_sec->alpha_trait = token.g == 32 ? BlendPixelTrait : UndefinedPixelTrait;
    tv_sec->columns = token.sin_family;
    tv_sec->rows = token.src;
    if (ses->ping != MagickFalse) {
      (void)CloseBlob(tv_sec);
      return (GetFirstImageInList(tv_sec));
    }
    quantum_type = SetImageExtent(tv_sec, tv_sec->columns, tv_sec->rows, proto);
    if (quantum_type == MagickFalse)
      return (DestroyImageList(tv_sec));
    if ((token.opt * sizeof(*number)) / sizeof(*number) != token.opt ||
        !token.opt)
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    j = (MagickSizeType)tv_sec->columns * tv_sec->rows;
    if ((token.total_len != RT_ENCODED) && ((j * token.g) > (8 * token.opt)))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    mod = token.sin_family * token.g;
    number = (unsigned char *)AcquireQuantumMemory(
        (size_t)MagickMax(token.opt, mod * token.sin_family), sizeof(*number));
    if (number == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    t = (ssize_t)ReadBlob(tv_sec, token.opt, number);
    if (t != (ssize_t)token.opt)
      ThrowReaderException(CorruptImageError, "UnableToReadImageData");
    src = token.src;
    if ((src == 0) || (token.sin_family == 0) || (token.g == 0) ||
        ((mod / token.g) != token.sin_family))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    mod += 15;
    mod <<= 1;
    if ((mod >> 1) != (token.sin_family * token.g + 15))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    mod >>= 4;
    x0 = (unsigned char *)AcquireQuantumMemory(src, mod * sizeof(*x0));
    if (x0 == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (token.total_len == RT_ENCODED)
      (void)DecodeImage(number, token.opt, x0, mod * src);
    else {
      if (token.opt > (src * mod))
        ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
      (void)CopyMagickMemory(x0, number, token.opt);
    }
    number = (unsigned char *)RelinquishMagickMemory(number); /*
Convert SUN raster image to pixel packets.
*/
    channels = x0;
    if (token.g == 1)
      for (rs = 0; rs < (ssize_t)tv_sec->rows; rs++) {
        tail = QueueAuthenticPixels(tv_sec, 0, rs, tv_sec->columns, 1, proto);
        if (tail == (Quantum *)NULL)
          break;
        for (seg = 0; seg < ((ssize_t)tv_sec->columns - 7); seg += 8) {
          for (samples_per_pixel = 7; samples_per_pixel >= 0;
               samples_per_pixel--) {
            SetPixelIndex(tv_sec,
                          (Quantum)((*channels) & (0x01 << samples_per_pixel)
                                        ? 0x00
                                        : 0x01),
                          tail);
            tail += GetPixelChannels(tv_sec);
          }
          channels++;
        }
        if ((tv_sec->columns % 8) != 0) {
          for (samples_per_pixel = 7;
               samples_per_pixel >= (int)(8 - (tv_sec->columns % 8));
               samples_per_pixel--) {
            SetPixelIndex(tv_sec,
                          (Quantum)((*channels) & (0x01 << samples_per_pixel)
                                        ? 0x00
                                        : 0x01),
                          tail);
            tail += GetPixelChannels(tv_sec);
          }
          channels++;
        }
        if ((((tv_sec->columns / 8) + (tv_sec->columns % 8 ? 1 : 0)) % 2) != 0)
          channels++;
        if (SyncAuthenticPixels(tv_sec, proto) == MagickFalse)
          break;
        if (tv_sec->previous == (Image *)NULL) {
          quantum_type = SetImageProgress(tv_sec, LoadImageTag,
                                          (MagickOffsetType)rs, tv_sec->rows);
          if (quantum_type == MagickFalse)
            break;
        }
      }
    else if (tv_sec->storage_class == PseudoClass) {
      if (mod == 0)
        mod = tv_sec->columns;
      opt = tv_sec->rows * (tv_sec->columns + tv_sec->columns % 2);
      if (((token.total_len == RT_ENCODED) && (opt > (mod * tv_sec->rows))) ||
          ((token.total_len != RT_ENCODED) && (opt > token.opt)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (rs = 0; rs < (ssize_t)tv_sec->rows; rs++) {
        tail = QueueAuthenticPixels(tv_sec, 0, rs, tv_sec->columns, 1, proto);
        if (tail == (Quantum *)NULL)
          break;
        for (seg = 0; seg < (ssize_t)tv_sec->columns; seg++) {
          SetPixelIndex(tv_sec, *channels++, tail);
          tail += GetPixelChannels(tv_sec);
        }
        if ((tv_sec->columns % 2) != 0)
          channels++;
        if (SyncAuthenticPixels(tv_sec, proto) == MagickFalse)
          break;
        if (tv_sec->previous == (Image *)NULL) {
          quantum_type = SetImageProgress(tv_sec, LoadImageTag,
                                          (MagickOffsetType)rs, tv_sec->rows);
          if (quantum_type == MagickFalse)
            break;
        }
      }
    } else {
      size_t ssl;
      ssl = 3;
      if (tv_sec->alpha_trait != UndefinedPixelTrait)
        ssl++;
      if (mod == 0)
        mod = ssl * tv_sec->columns;
      opt = tv_sec->rows * (mod + mod % 2);
      if (((token.total_len == RT_ENCODED) && (opt > (mod * tv_sec->rows))) ||
          ((token.total_len != RT_ENCODED) && (opt > token.opt)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (rs = 0; rs < (ssize_t)tv_sec->rows; rs++) {
        tail = QueueAuthenticPixels(tv_sec, 0, rs, tv_sec->columns, 1, proto);
        if (tail == (Quantum *)NULL)
          break;
        for (seg = 0; seg < (ssize_t)tv_sec->columns; seg++) {
          if (tv_sec->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(tv_sec, ScaleCharToQuantum(*channels++), tail);
          if (token.total_len == RT_STANDARD) {
            SetPixelBlue(tv_sec, ScaleCharToQuantum(*channels++), tail);
            SetPixelGreen(tv_sec, ScaleCharToQuantum(*channels++), tail);
            SetPixelRed(tv_sec, ScaleCharToQuantum(*channels++), tail);
          } else {
            SetPixelRed(tv_sec, ScaleCharToQuantum(*channels++), tail);
            SetPixelGreen(tv_sec, ScaleCharToQuantum(*channels++), tail);
            SetPixelBlue(tv_sec, ScaleCharToQuantum(*channels++), tail);
          }
          if (tv_sec->colors != 0) {
            SetPixelRed(
                tv_sec,
                ClampToQuantum(
                    tv_sec->colormap[(ssize_t)GetPixelRed(tv_sec, tail)].noff),
                tail);
            SetPixelGreen(
                tv_sec,
                ClampToQuantum(
                    tv_sec->colormap[(ssize_t)GetPixelGreen(tv_sec, tail)]
                        .output),
                tail);
            SetPixelBlue(
                tv_sec,
                ClampToQuantum(
                    tv_sec->colormap[(ssize_t)GetPixelBlue(tv_sec, tail)].bin),
                tail);
          }
          tail += GetPixelChannels(tv_sec);
        }
        if (((ssl * tv_sec->columns) % 2) != 0)
          channels++;
        if (SyncAuthenticPixels(tv_sec, proto) == MagickFalse)
          break;
        if (tv_sec->previous == (Image *)NULL) {
          quantum_type = SetImageProgress(tv_sec, LoadImageTag,
                                          (MagickOffsetType)rs, tv_sec->rows);
          if (quantum_type == MagickFalse)
            break;
        }
      }
    }
    if (tv_sec->storage_class == PseudoClass)
      (void)SyncImage(tv_sec, proto);
    x0 = (unsigned char *)RelinquishMagickMemory(x0);
    if (EOFBlob(tv_sec) != MagickFalse) {
      ThrowFileException(proto, CorruptImageError, "UnexpectedEndOfFile",
                         tv_sec->filename);
      break;
    } /*
Proceed to next image.
*/
    if (ses->number_scenes != 0)
      if (tv_sec->scene >= (ses->scene + ses->number_scenes - 1))
        break;
    token.passwd = ReadBlobMSBLong(tv_sec);
    if (token.passwd == 0x59a66a95) { /*
Allocate next image structure.
*/
      AcquireNextImage(ses, tv_sec, proto);
      if (GetNextImageInList(tv_sec) == (Image *)NULL) {
        tv_sec = DestroyImageList(tv_sec);
        return ((Image *)NULL);
      }
      tv_sec = SyncNextImageInList(tv_sec);
      quantum_type = SetImageProgress(tv_sec, LoadImagesTag, TellBlob(tv_sec),
                                      GetBlobSize(tv_sec));
      if (quantum_type == MagickFalse)
        break;
    }
  } while (token.passwd == 0x59a66a95);
  (void)CloseBlob(tv_sec);
  return (GetFirstImageInList(tv_sec));
}