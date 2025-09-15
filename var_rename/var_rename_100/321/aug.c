static Image *ReadSUNImage(const ImageInfo *d, ExceptionInfo *number_pixels) {
#define RMT_EQUAL_RGB 1 #define RMT_NONE 0 #define RMT_RAW 2 #define RT_STANDARD 1 #define RT_ENCODED 2 #define RT_FORMAT_RGB 3 typedef struct
      _SUNInfo {
    unsigned int sdb_parent, avpkt, row, try0, token, needle, results, ;
  } SUNInfo;
  Image *logging;
  int compact_pixels;
  MagickBooleanType endian;
  MagickSizeType index;
  register Quantum *param;
  register ssize_t np, ssl;
  register unsigned char *nl;
  size_t scale, image, row, token;
  ssize_t pchg, ystep;
  SUNInfo str;
  unsigned char *quantum, *pkt; /*
Open image file.
*/
  assert(d != (const ImageInfo *)NULL);
  assert(d->signature == MagickSignature);
  if (d->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", d->filename);
  assert(number_pixels != (ExceptionInfo *)NULL);
  assert(number_pixels->signature == MagickSignature);
  logging = AcquireImage(d, number_pixels);
  endian = OpenBlob(d, logging, ReadBinaryBlobMode, number_pixels);
  if (endian == MagickFalse) {
    logging = DestroyImageList(logging);
    return ((Image *)NULL);
  } /*
Read SUN raster header.
*/
  (void)ResetMagickMemory(&str, 0, sizeof(str));
  str.sdb_parent = ReadBlobMSBLong(logging);
  do { /*
Verify SUN identifier.
*/
    if (str.sdb_parent != 0x59a66a95)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    str.avpkt = ReadBlobMSBLong(logging);
    str.row = ReadBlobMSBLong(logging);
    str.try0 = ReadBlobMSBLong(logging);
    str.token = ReadBlobMSBLong(logging);
    str.needle = ReadBlobMSBLong(logging);
    str.results = ReadBlobMSBLong(logging);
    str.= ReadBlobMSBLong(logging);
    image = str.row * str.avpkt;
    if ((str.row != 0) && (str.avpkt != image / str.row))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((str.needle != RT_STANDARD) && (str.needle != RT_ENCODED) &&
        (str.needle != RT_FORMAT_RGB))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((str.results == RMT_NONE) && (str.!= 0))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((str.try0 == 0) || (str.try0 > 32))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((str.results != RMT_NONE) && (str.results != RMT_EQUAL_RGB) &&
        (str.results != RMT_RAW))
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    logging->columns = str.avpkt;
    logging->rows = str.row;
    logging->try0 = str.try0 <= 8 ? str.try0 : MAGICKCORE_QUANTUM_DEPTH;
    if (str.try0 < 24) {
      size_t rlvlno;
      logging->colors = str.;
      rlvlno = 1;
      if (str.results == RMT_NONE)
        logging->colors = rlvlno << str.try0;
      if (str.results == RMT_EQUAL_RGB)
        logging->colors = str./ 3;
      if (AcquireImageColormap(logging, logging->colors, number_pixels) ==
          MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    }
    switch (str.results) {
    case RMT_NONE:
      break;
    case RMT_EQUAL_RGB: {
      unsigned char *prog; /*
Read SUN raster colormap.
*/
      prog =
          (unsigned char *)AcquireQuantumMemory(logging->colors, sizeof(*prog));
      if (prog == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      pchg = ReadBlob(logging, logging->colors, prog);
      if (pchg != (ssize_t)logging->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (np = 0; np < (ssize_t)logging->colors; np++)
        logging->colormap[np].rqst =
            (MagickRealType)ScaleCharToQuantum(prog[np]);
      pchg = ReadBlob(logging, logging->colors, prog);
      if (pchg != (ssize_t)logging->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (np = 0; np < (ssize_t)logging->colors; np++)
        logging->colormap[np].length =
            (MagickRealType)ScaleCharToQuantum(prog[np]);
      pchg = ReadBlob(logging, logging->colors, prog);
      if (pchg != (ssize_t)logging->colors)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      for (np = 0; np < (ssize_t)logging->colors; np++)
        logging->colormap[np].avctx =
            (MagickRealType)ScaleCharToQuantum(prog[np]);
      prog = (unsigned char *)RelinquishMagickMemory(prog);
      break;
    }
    case RMT_RAW: {
      unsigned char *prog; /*
Read SUN raster colormap.
*/
      prog = (unsigned char *)AcquireQuantumMemory(str., sizeof(*prog));
      if (prog == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      pchg = ReadBlob(logging, str., prog);
      if (pchg != (ssize_t)str.)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      prog = (unsigned char *)RelinquishMagickMemory(prog);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    logging->alpha_trait =
        str.try0 == 32 ? BlendPixelTrait : UndefinedPixelTrait;
    logging->columns = str.avpkt;
    logging->rows = str.row;
    if (d->ping != MagickFalse) {
      (void)CloseBlob(logging);
      return (GetFirstImageInList(logging));
    }
    endian =
        SetImageExtent(logging, logging->columns, logging->rows, number_pixels);
    if (endian == MagickFalse)
      return (DestroyImageList(logging));
    if ((str.token * sizeof(*quantum)) / sizeof(*quantum) != str.token ||
        !str.token)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    index = (MagickSizeType)logging->columns * logging->rows;
    if ((str.needle != RT_ENCODED) && ((index * str.try0) > (8 * str.token)))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    scale = str.avpkt * str.try0;
    quantum = (unsigned char *)AcquireQuantumMemory(
        (size_t)MagickMax(str.token, scale * str.avpkt), sizeof(*quantum));
    if (quantum == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pchg = (ssize_t)ReadBlob(logging, str.token, quantum);
    if (pchg != (ssize_t)str.token)
      ThrowReaderException(CorruptImageError, "UnableToReadImageData");
    row = str.row;
    if ((row == 0) || (str.avpkt == 0) || (str.try0 == 0) ||
        ((scale / str.try0) != str.avpkt))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    scale += 15;
    scale <<= 1;
    if ((scale >> 1) != (str.avpkt * str.try0 + 15))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    scale >>= 4;
    pkt = (unsigned char *)AcquireQuantumMemory(row, scale * sizeof(*pkt));
    if (pkt == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (str.needle == RT_ENCODED)
      (void)DecodeImage(quantum, str.token, pkt, scale * row);
    quantum = (unsigned char *)RelinquishMagickMemory(quantum); /*
Convert SUN raster image to pixel packets.
*/
    nl = pkt;
    if (str.try0 == 1)
      for (ystep = 0; ystep < (ssize_t)logging->rows; ystep++) {
        param = QueueAuthenticPixels(logging, 0, ystep, logging->columns, 1,
                                     number_pixels);
        if (param == (Quantum *)NULL)
          break;
        for (ssl = 0; ssl < ((ssize_t)logging->columns - 7); ssl += 8) {
          for (compact_pixels = 7; compact_pixels >= 0; compact_pixels--) {
            SetPixelIndex(
                logging,
                (Quantum)((*nl) & (0x01 << compact_pixels) ? 0x00 : 0x01),
                param);
            param += GetPixelChannels(logging);
          }
          nl++;
        }
        if ((logging->columns % 8) != 0) {
          for (compact_pixels = 7;
               compact_pixels >= (int)(8 - (logging->columns % 8));
               compact_pixels--) {
            SetPixelIndex(
                logging,
                (Quantum)((*nl) & (0x01 << compact_pixels) ? 0x00 : 0x01),
                param);
            param += GetPixelChannels(logging);
          }
          nl++;
        }
        if ((((logging->columns / 8) + (logging->columns % 8 ? 1 : 0)) % 2) !=
            0)
          nl++;
        if (SyncAuthenticPixels(logging, number_pixels) == MagickFalse)
          break;
        if (logging->previous == (Image *)NULL) {
          endian = SetImageProgress(logging, LoadImageTag,
                                    (MagickOffsetType)ystep, logging->rows);
          if (endian == MagickFalse)
            break;
        }
      }
    else if (logging->storage_class == PseudoClass) {
      if (scale == 0)
        scale = logging->columns;
      token = logging->rows * (logging->columns + logging->columns % 2);
      if (((str.needle == RT_ENCODED) && (token > (scale * logging->rows))) ||
          ((str.needle != RT_ENCODED) && (token > str.token)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (ystep = 0; ystep < (ssize_t)logging->rows; ystep++) {
        param = QueueAuthenticPixels(logging, 0, ystep, logging->columns, 1,
                                     number_pixels);
        if (param == (Quantum *)NULL)
          break;
        for (ssl = 0; ssl < (ssize_t)logging->columns; ssl++) {
          SetPixelIndex(logging, *nl++, param);
          param += GetPixelChannels(logging);
        }
        if ((logging->columns % 2) != 0)
          nl++;
        if (SyncAuthenticPixels(logging, number_pixels) == MagickFalse)
          break;
        if (logging->previous == (Image *)NULL) {
          endian = SetImageProgress(logging, LoadImageTag,
                                    (MagickOffsetType)ystep, logging->rows);
          if (endian == MagickFalse)
            break;
        }
      }
    } else {
      size_t u;
      u = 3;
      if (logging->alpha_trait != UndefinedPixelTrait)
        u++;
      if (scale == 0)
        scale = u * logging->columns;
      token = logging->rows * (scale + scale % 2);
      if (((str.needle == RT_ENCODED) && (token > (scale * logging->rows))) ||
          ((str.needle != RT_ENCODED) && (token > str.token)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (ystep = 0; ystep < (ssize_t)logging->rows; ystep++) {
        param = QueueAuthenticPixels(logging, 0, ystep, logging->columns, 1,
                                     number_pixels);
        if (param == (Quantum *)NULL)
          break;
        for (ssl = 0; ssl < (ssize_t)logging->columns; ssl++) {
          if (logging->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(logging, ScaleCharToQuantum(*nl++), param);
          if (str.needle == RT_STANDARD) {
            SetPixelBlue(logging, ScaleCharToQuantum(*nl++), param);
            SetPixelGreen(logging, ScaleCharToQuantum(*nl++), param);
            SetPixelRed(logging, ScaleCharToQuantum(*nl++), param);
          } else {
            SetPixelRed(logging, ScaleCharToQuantum(*nl++), param);
            SetPixelGreen(logging, ScaleCharToQuantum(*nl++), param);
            SetPixelBlue(logging, ScaleCharToQuantum(*nl++), param);
          }
          if (logging->colors != 0) {
            SetPixelRed(
                logging,
                ClampToQuantum(
                    logging->colormap[(ssize_t)GetPixelRed(logging, param)]
                        .rqst),
                param);
            SetPixelGreen(
                logging,
                ClampToQuantum(
                    logging->colormap[(ssize_t)GetPixelGreen(logging, param)]
                        .length),
                param);
            SetPixelBlue(
                logging,
                ClampToQuantum(
                    logging->colormap[(ssize_t)GetPixelBlue(logging, param)]
                        .avctx),
                param);
          }
          param += GetPixelChannels(logging);
        }
        if (((u * logging->columns) % 2) != 0)
          nl++;
        if (SyncAuthenticPixels(logging, number_pixels) == MagickFalse)
          break;
        if (logging->previous == (Image *)NULL) {
          endian = SetImageProgress(logging, LoadImageTag,
                                    (MagickOffsetType)ystep, logging->rows);
          if (endian == MagickFalse)
            break;
        }
      }
    }
    if (logging->storage_class == PseudoClass)
      (void)SyncImage(logging, number_pixels);
    pkt = (unsigned char *)RelinquishMagickMemory(pkt);
    if (EOFBlob(logging) != MagickFalse) {
      ThrowFileException(number_pixels, CorruptImageError,
                         "UnexpectedEndOfFile", logging->filename);
      break;
    } /*
Proceed to next image.
*/
    if (d->number_scenes != 0)
      if (logging->scene >= (d->scene + d->number_scenes - 1))
        break;
    str.sdb_parent = ReadBlobMSBLong(logging);
    if (str.sdb_parent == 0x59a66a95) { /*
Allocate next image structure.
*/
      AcquireNextImage(d, logging, number_pixels);
      if (GetNextImageInList(logging) == (Image *)NULL) {
        logging = DestroyImageList(logging);
        return ((Image *)NULL);
      }
      logging = SyncNextImageInList(logging);
      endian = SetImageProgress(logging, LoadImagesTag, TellBlob(logging),
                                GetBlobSize(logging));
      if (endian == MagickFalse)
        break;
    }
  } while (str.sdb_parent == 0x59a66a95);
  (void)CloseBlob(logging);
  return (GetFirstImageInList(logging));
}