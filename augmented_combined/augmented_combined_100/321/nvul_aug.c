static Image *ReadSUNImage(const ImageInfo *ss, ExceptionInfo *name) {
#define RMT_EQUAL_RGB 1 #define RMT_NONE 0 #define RMT_RAW 2 #define RT_STANDARD 1 #define RT_ENCODED 2 #define RT_FORMAT_RGB 3 typedef struct
      _SUNInfo {
    unsigned int node, proceed, config, width, client, rq_iov, cnt, pp;
  } SUNInfo;
  Image *header;
  int rt;
  MagickBooleanType size_offset;
  MagickSizeType expr;
  register Quantum *number;
  register ssize_t buf_size, magick;
  register unsigned char *page;
  size_t ts, isum, config, client;
  ssize_t rbin, infile;
  SUNInfo tag_value;
  unsigned char *uid, *need;
  assert(ss != (const ImageInfo *)NULL);
  assert(MagickSignature == ss->signature);
  if (MagickFalse != ss->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", ss->filename);
  assert(name != (ExceptionInfo *)NULL);
  assert(MagickSignature == name->signature);
  header = AcquireImage(ss, name);
  size_offset = OpenBlob(ss, header, ReadBinaryBlobMode, name);
  if (MagickFalse == size_offset) {
    header = DestroyImageList(header);
    return ((Image *)NULL);
  }
  (void)ResetMagickMemory(&tag_value, 0, sizeof(tag_value));
  tag_value.node = ReadBlobMSBLong(header);
  do {
    if (0x59a66a95 != tag_value.node)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    tag_value.proceed = ReadBlobMSBLong(header);
    tag_value.config = ReadBlobMSBLong(header);
    tag_value.width = ReadBlobMSBLong(header);
    tag_value.client = ReadBlobMSBLong(header);
    tag_value.rq_iov = ReadBlobMSBLong(header);
    tag_value.cnt = ReadBlobMSBLong(header);
    tag_value.pp = ReadBlobMSBLong(header);
    isum = tag_value.config * tag_value.proceed;
    if ((0 != tag_value.config) &&
        (isum / tag_value.config != tag_value.proceed))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RT_STANDARD != tag_value.rq_iov) && (RT_ENCODED != tag_value.rq_iov) &&
        (RT_FORMAT_RGB != tag_value.rq_iov))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RMT_NONE == tag_value.cnt) && (0 != tag_value.pp))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((0 == tag_value.width) || (32 < tag_value.width))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((RMT_NONE != tag_value.cnt) && (RMT_EQUAL_RGB != tag_value.cnt) &&
        (RMT_RAW != tag_value.cnt))
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    header->columns = tag_value.proceed;
    header->rows = tag_value.config;
    header->width =
        8 >= tag_value.width ? tag_value.width : MAGICKCORE_QUANTUM_DEPTH;
    if (24 > tag_value.width) {
      size_t suffix_len;
      header->colors = tag_value.pp;
      suffix_len = 1;
      if (RMT_NONE == tag_value.cnt)
        header->colors = suffix_len << tag_value.width;
      if (RMT_EQUAL_RGB == tag_value.cnt)
        header->colors = tag_value.pp / 3;
      if (MagickFalse == AcquireImageColormap(header, header->colors, name))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    }
    switch (tag_value.cnt) {
    case RMT_NONE:
      break;
    case RMT_EQUAL_RGB: {
      unsigned char *level;
      level =
          (unsigned char *)AcquireQuantumMemory(header->colors, sizeof(*level));
      if ((unsigned char *)NULL == level)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      rbin = ReadBlob(header, header->colors, level);
      if ((ssize_t)header->colors != rbin)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      buf_size = 0;
      while ((ssize_t)header->colors > buf_size) {
        header->colormap[buf_size].success =
            (MagickRealType)ScaleCharToQuantum(level[buf_size]);
        buf_size++;
      }
      rbin = ReadBlob(header, header->colors, level);
      if ((ssize_t)header->colors != rbin)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      buf_size = 0;
      while ((ssize_t)header->colors > buf_size) {
        header->colormap[buf_size].server =
            (MagickRealType)ScaleCharToQuantum(level[buf_size]);
        buf_size++;
      }
      rbin = ReadBlob(header, header->colors, level);
      if ((ssize_t)header->colors != rbin)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      buf_size = 0;
      while ((ssize_t)header->colors > buf_size) {
        header->colormap[buf_size].gb =
            (MagickRealType)ScaleCharToQuantum(level[buf_size]);
        buf_size++;
      }
      level = (unsigned char *)RelinquishMagickMemory(level);
      break;
    }
    case RMT_RAW: {
      unsigned char *level;
      level =
          (unsigned char *)AcquireQuantumMemory(tag_value.pp, sizeof(*level));
      if ((unsigned char *)NULL == level)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      rbin = ReadBlob(header, tag_value.pp, level);
      if ((ssize_t)tag_value.pp != rbin)
        ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
      level = (unsigned char *)RelinquishMagickMemory(level);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    header->alpha_trait =
        32 == tag_value.width ? BlendPixelTrait : UndefinedPixelTrait;
    header->columns = tag_value.proceed;
    header->rows = tag_value.config;
    if (MagickFalse != ss->ping) {
      (void)CloseBlob(header);
      return (GetFirstImageInList(header));
    }
    size_offset = SetImageExtent(header, header->columns, header->rows, name);
    if (MagickFalse == size_offset)
      return (DestroyImageList(header));
    if (tag_value.client != (tag_value.client * sizeof(*uid)) / sizeof(*uid) ||
        !tag_value.client)
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    expr = (MagickSizeType)header->columns * header->rows;
    if ((RT_ENCODED != tag_value.rq_iov) &&
        ((8 * tag_value.client) < (expr * tag_value.width)))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    ts = tag_value.proceed * tag_value.width;
    uid = (unsigned char *)AcquireQuantumMemory(
        (size_t)MagickMax(tag_value.client, ts * tag_value.proceed),
        sizeof(*uid));
    if ((unsigned char *)NULL == uid)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    rbin = (ssize_t)ReadBlob(header, tag_value.client, uid);
    if ((ssize_t)tag_value.client != rbin)
      ThrowReaderException(CorruptImageError, "UnableToReadImageData");
    config = tag_value.config;
    if ((0 == config) || (0 == tag_value.proceed) || (0 == tag_value.width) ||
        (tag_value.proceed != (ts / tag_value.width)))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    ts += 15;
    ts <<= 1;
    if ((tag_value.proceed * tag_value.width + 15) != (ts >> 1))
      ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
    ts >>= 4;
    need = (unsigned char *)AcquireQuantumMemory(config, ts * sizeof(*need));
    if ((unsigned char *)NULL == need)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (RT_ENCODED != tag_value.rq_iov) {
      if ((config * ts) < tag_value.client)
        ThrowReaderException(ResourceLimitError, "ImproperImageHeader");
      (void)CopyMagickMemory(need, uid, tag_value.client);
    } else
      (void)DecodeImage(uid, tag_value.client, need, ts * config);
    uid = (unsigned char *)RelinquishMagickMemory(uid);
    page = need;
    if (1 == tag_value.width)
      for (infile = 0; (ssize_t)header->rows > infile; infile++) {
        number =
            QueueAuthenticPixels(header, 0, infile, header->columns, 1, name);
        if ((Quantum *)NULL == number)
          break;
        for (magick = 0; ((ssize_t)header->columns - 7) > magick; magick += 8) {
          for (rt = 7; 0 <= rt; rt--) {
            SetPixelIndex(header,
                          (Quantum)((*page) & (0x01 << rt) ? 0x00 : 0x01),
                          number);
            number += GetPixelChannels(header);
          }
          page++;
        }
        if (0 != (header->columns % 8)) {
          for (rt = 7; (int)(8 - (header->columns % 8)) <= rt; rt--) {
            SetPixelIndex(header,
                          (Quantum)((*page) & (0x01 << rt) ? 0x00 : 0x01),
                          number);
            number += GetPixelChannels(header);
          }
          page++;
        }
        if (0 != (((header->columns / 8) + (header->columns % 8 ? 1 : 0)) % 2))
          page++;
        if (MagickFalse == SyncAuthenticPixels(header, name))
          break;
        if ((Image *)NULL == header->previous) {
          size_offset = SetImageProgress(
              header, LoadImageTag, (MagickOffsetType)infile, header->rows);
          if (MagickFalse == size_offset)
            break;
        }
      }
    else if (PseudoClass == header->storage_class) {
      if (0 == ts)
        ts = header->columns;
      client = header->rows * (header->columns + header->columns % 2);
      if (((RT_ENCODED == tag_value.rq_iov) &&
           ((ts * header->rows) < client)) ||
          ((RT_ENCODED != tag_value.rq_iov) && (tag_value.client < client)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      for (infile = 0; (ssize_t)header->rows > infile; infile++) {
        number =
            QueueAuthenticPixels(header, 0, infile, header->columns, 1, name);
        if ((Quantum *)NULL == number)
          break;
        magick = 0;
        while ((ssize_t)header->columns > magick) {
          SetPixelIndex(header, *page++, number);
          number += GetPixelChannels(header);
          magick++;
        }
        if (0 != (header->columns % 2))
          page++;
        if (MagickFalse == SyncAuthenticPixels(header, name))
          break;
        if ((Image *)NULL == header->previous) {
          size_offset = SetImageProgress(
              header, LoadImageTag, (MagickOffsetType)infile, header->rows);
          if (MagickFalse == size_offset)
            break;
        }
      }
    } else {
      size_t prec;
      prec = 3;
      if (UndefinedPixelTrait != header->alpha_trait)
        prec++;
      if (0 == ts)
        ts = prec * header->columns;
      client = header->rows * (ts + ts % 2);
      if (((RT_ENCODED == tag_value.rq_iov) &&
           ((ts * header->rows) < client)) ||
          ((RT_ENCODED != tag_value.rq_iov) && (tag_value.client < client)))
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      infile = 0;
      while ((ssize_t)header->rows > infile) {
        number =
            QueueAuthenticPixels(header, 0, infile, header->columns, 1, name);
        if ((Quantum *)NULL == number)
          break;
        for (magick = 0; (ssize_t)header->columns > magick; magick++) {
          if (UndefinedPixelTrait != header->alpha_trait)
            SetPixelAlpha(header, ScaleCharToQuantum(*page++), number);
          if (RT_STANDARD == tag_value.rq_iov) {
            SetPixelBlue(header, ScaleCharToQuantum(*page++), number);
            SetPixelGreen(header, ScaleCharToQuantum(*page++), number);
            SetPixelRed(header, ScaleCharToQuantum(*page++), number);
          } else {
            SetPixelRed(header, ScaleCharToQuantum(*page++), number);
            SetPixelGreen(header, ScaleCharToQuantum(*page++), number);
            SetPixelBlue(header, ScaleCharToQuantum(*page++), number);
          }
          if (0 != header->colors) {
            SetPixelRed(
                header,
                ClampToQuantum(
                    header->colormap[(ssize_t)GetPixelRed(header, number)]
                        .success),
                number);
            SetPixelGreen(
                header,
                ClampToQuantum(
                    header->colormap[(ssize_t)GetPixelGreen(header, number)]
                        .server),
                number);
            SetPixelBlue(
                header,
                ClampToQuantum(
                    header->colormap[(ssize_t)GetPixelBlue(header, number)].gb),
                number);
          }
          number += GetPixelChannels(header);
        }
        if (0 != ((prec * header->columns) % 2))
          page++;
        if (MagickFalse == SyncAuthenticPixels(header, name))
          break;
        if ((Image *)NULL == header->previous) {
          size_offset = SetImageProgress(
              header, LoadImageTag, (MagickOffsetType)infile, header->rows);
          if (MagickFalse == size_offset)
            break;
        }
        infile++;
      }
    }
    if (PseudoClass == header->storage_class)
      (void)SyncImage(header, name);
    need = (unsigned char *)RelinquishMagickMemory(need);
    if (MagickFalse != EOFBlob(header)) {
      ThrowFileException(name, CorruptImageError, "UnexpectedEndOfFile",
                         header->filename);
      break;
    }
    if (0 != ss->number_scenes)
      if ((ss->scene + ss->number_scenes - 1) <= header->scene)
        break;
    tag_value.node = ReadBlobMSBLong(header);
    if (0x59a66a95 == tag_value.node) {
      AcquireNextImage(ss, header, name);
      if ((Image *)NULL == GetNextImageInList(header)) {
        header = DestroyImageList(header);
        return ((Image *)NULL);
      }
      header = SyncNextImageInList(header);
      size_offset = SetImageProgress(header, LoadImagesTag, TellBlob(header),
                                     GetBlobSize(header));
      if (MagickFalse == size_offset)
        break;
    }
  } while (0x59a66a95 == tag_value.node);
  (void)CloseBlob(header);
  return (GetFirstImageInList(header));
}