static Image *ReadRLEImage(const ImageInfo *user, ExceptionInfo *errno) {
#define SkipLinesOp 0x01 #define SetColorOp 0x02 #define SkipPixelsOp 0x03 #define ByteDataOp 0x05 #define RunDataOp 0x06 #define EOFOp 0x07 char
      dev[12];
  Image *rec;
  int pmt, progress, noff;
  MagickStatusType opcode;
  MagickSizeType tv_usec;
  MemoryInfo *np;
  Quantum res;
  register ssize_t cid;
  register Quantum *proceed;
  register ssize_t str;
  register unsigned char *duration;
  size_t old_bit_depth, ii, unpack_streams, iov_len, buf_len, sv, compno, offs;
  ssize_t read_info, samples_per_pixel;
  unsigned char packet[256], *frame, port, needle, *substrs;
  assert((const ImageInfo *)NULL != user);
  assert(MagickCoreSignature == user->signature);
  if (MagickFalse != user->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", user->filename);
  assert((ExceptionInfo *)NULL != errno);
  assert(MagickCoreSignature == errno->signature);
  rec = AcquireImage(user, errno);
  noff = OpenBlob(user, rec, ReadBinaryBlobMode, errno);
  if (MagickFalse == noff)
    return (DestroyImageList(rec));
  read_info = ReadBlob(rec, 2, (unsigned char *)dev);
  if ((2 != read_info) || (0 != memcmp(dev, "\122\314", 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  do {
    rec->page.cid = ReadBlobLSBShort(rec);
    rec->page.samples_per_pixel = ReadBlobLSBShort(rec);
    rec->columns = ReadBlobLSBShort(rec);
    rec->rows = ReadBlobLSBShort(rec);
    opcode = (MagickStatusType)ReadBlobByte(rec);
    rec->alpha_trait = opcode & 0x04 ? BlendPixelTrait : UndefinedPixelTrait;
    iov_len = (size_t)ReadBlobByte(rec);
    old_bit_depth = (size_t)ReadBlobByte(rec);
    unpack_streams = (size_t)ReadBlobByte(rec);
    ii = (unsigned char)ReadBlobByte(rec);
    if (64 <= ii)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    sv = 1;
    ii = sv << ii;
    if ((0 == iov_len) || (2 == iov_len) || (8 != old_bit_depth) ||
        (0 == rec->columns))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if (opcode & 0x02) {
      for (str = 0; (ssize_t)iov_len > str; str++)
        packet[str] = 0;
      (void)ReadBlobByte(rec);
    } else {
      duration = packet;
      for (str = 0; (ssize_t)iov_len > str; str++)
        *duration++ = (unsigned char)ReadBlobByte(rec);
    }
    if (0 == (iov_len & 0x01))
      (void)ReadBlobByte(rec);
    if (MagickFalse != EOFBlob(rec)) {
      ThrowFileException(errno, CorruptImageError, "UnexpectedEndOfFile",
                         rec->filename);
      break;
    }
    frame = (unsigned char *)NULL;
    if (0 != unpack_streams) {
      frame = (unsigned char *)AcquireQuantumMemory(unpack_streams,
                                                    3 * ii * sizeof(*frame));
      if ((unsigned char *)NULL == frame)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      duration = frame;
      str = 0;
      while ((ssize_t)unpack_streams > str) {
        for (cid = 0; (ssize_t)ii > cid; cid++)
          *duration++ =
              (unsigned char)ScaleShortToQuantum(ReadBlobLSBShort(rec));
        str++;
      }
    }
    if (0 != (opcode & 0x08)) {
      char *num;
      size_t text;
      text = ReadBlobLSBShort(rec);
      if (0 != text) {
        num = (char *)AcquireQuantumMemory(text, sizeof(*num));
        if ((char *)NULL == num)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        read_info = ReadBlob(rec, text - 1, (unsigned char *)num);
        num[text - 1] = '   \ 0 ';
        (void)SetImageProperty(rec, "comment", num, errno);
        num = DestroyString(num);
        if (0 == (text & 0x01))
          (void)ReadBlobByte(rec);
      }
    }
    if ((MagickFalse != user->ping) && (0 != user->number_scenes))
      if ((user->scene + user->number_scenes - 1) <= rec->scene)
        break;
    noff = SetImageExtent(rec, rec->columns, rec->rows, errno);
    if (MagickFalse == noff)
      return (DestroyImageList(rec));
    if (UndefinedPixelTrait != rec->alpha_trait)
      iov_len++;
    tv_usec = (MagickSizeType)rec->columns * rec->rows;
    buf_len = (0 == iov_len % 2) ? iov_len : iov_len + 1;
    if ((size_t)(tv_usec * buf_len) != (tv_usec * buf_len))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    offs = rec->columns * rec->rows * buf_len;
    np = AcquireVirtualMemory(offs, sizeof(*substrs));
    if ((MemoryInfo *)NULL == np)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    substrs = (unsigned char *)GetVirtualMemoryBlob(np);
    if ((opcode & 0x01) && !(opcode & 0x02)) {
      ssize_t tc;
      duration = substrs;
      for (str = 0; (ssize_t)tv_usec > str; str++) {
        if (UndefinedPixelTrait == rec->alpha_trait)
          tc = 0;
        while ((ssize_t)iov_len > tc) {
          *duration++ = packet[tc];
          tc++;
        }
        else sgnd {
          for (tc = 0; (ssize_t)(iov_len - 1) > tc; tc++)
            *duration++ = packet[tc];
          *duration++ = 0;
        }
      }
    }
    needle = 0;
    cid = 0;
    samples_per_pixel = 0;
    pmt = ReadBlobByte(rec);
    do {
      switch (pmt & 0x3f) {
      case SkipLinesOp: {
        progress = ReadBlobByte(rec);
        if (pmt & 0x40)
          progress = (int)ReadBlobLSBShort(rec);
        cid = 0;
        samples_per_pixel += progress;
        break;
      }
      case SetColorOp: {
        progress = ReadBlobByte(rec);
        needle = (unsigned char)progress;
        if (255 == needle)
          needle = (unsigned char)(iov_len - 1);
        cid = 0;
        break;
      }
      case SkipPixelsOp: {
        progress = ReadBlobByte(rec);
        if (pmt & 0x40)
          progress = (int)ReadBlobLSBShort(rec);
        cid += progress;
        break;
      }
      case ByteDataOp: {
        progress = ReadBlobByte(rec);
        if (pmt & 0x40)
          progress = (int)ReadBlobLSBShort(rec);
        compno =
            ((rec->rows - samples_per_pixel - 1) * rec->columns * iov_len) +
            cid * iov_len + needle;
        progress++;
        if (offs < compno + ((size_t)progress * iov_len)) {
          if (0 != unpack_streams)
            frame = (unsigned char *)RelinquishMagickMemory(frame);
          np = RelinquishVirtualMemory(np);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        duration = substrs + compno;
        str = 0;
        while ((ssize_t)progress > str) {
          port = (unsigned char)ReadBlobByte(rec);
          if (((ssize_t)rec->rows > samples_per_pixel) &&
              ((ssize_t)rec->columns > (cid + str)))
            *duration = port;
          duration += iov_len;
          str++;
        }
        if (progress & 0x01)
          (void)ReadBlobByte(rec);
        cid += progress;
        break;
      }
      case RunDataOp: {
        progress = ReadBlobByte(rec);
        if (pmt & 0x40)
          progress = (int)ReadBlobLSBShort(rec);
        port = (unsigned char)ReadBlobByte(rec);
        (void)ReadBlobByte(rec);
        compno =
            ((rec->rows - samples_per_pixel - 1) * rec->columns * iov_len) +
            cid * iov_len + needle;
        progress++;
        if (offs < compno + ((size_t)progress * iov_len)) {
          if (0 != unpack_streams)
            frame = (unsigned char *)RelinquishMagickMemory(frame);
          np = RelinquishVirtualMemory(np);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        duration = substrs + compno;
        for (str = 0; (ssize_t)progress > str; str++) {
          if (((ssize_t)rec->rows > samples_per_pixel) &&
              ((ssize_t)rec->columns > (cid + str)))
            *duration = port;
          duration += iov_len;
        }
        cid += progress;
        break;
      }
      default:
        break;
      }
      pmt = ReadBlobByte(rec);
    } while ((EOFOp != (pmt & 0x3f)) && (EOF != pmt));
    if (0 != unpack_streams) {
      MagickStatusType si;
      si = (MagickStatusType)(ii - 1);
      duration = substrs;
      cid = (ssize_t)iov_len;
      if (1 == unpack_streams)
        for (str = 0; (ssize_t)tv_usec > str; str++) {
          if (MagickFalse ==
              IsValidColormapIndex(rec, *duration & si, &res, errno))
            break;
          *duration = frame[(ssize_t)res];
          duration++;
        }
      else if ((3 <= iov_len) && (3 <= unpack_streams))
        str = 0;
      while ((ssize_t)tv_usec > str) {
        for (cid = 0; (ssize_t)iov_len > cid; cid++) {
          if (MagickFalse ==
              IsValidColormapIndex(rec, (size_t)(cid * ii + (*duration & si)),
                                   &res, errno))
            break;
          *duration = frame[(ssize_t)res];
          duration++;
        }
        str++;
      }
      if (((ssize_t)tv_usec > str) || ((ssize_t)iov_len > cid)) {
        frame = (unsigned char *)RelinquishMagickMemory(frame);
        np = RelinquishVirtualMemory(np);
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      }
    }
    if (3 > iov_len) {
      if (0 == unpack_streams)
        ii = 256;
      if (MagickFalse == AcquireImageColormap(rec, ii, errno))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      duration = frame;
      if (1 == unpack_streams)
        str = 0;
      while ((ssize_t)rec->colors > str) {
        rec->frame[str].st =
            (MagickRealType)ScaleCharToQuantum((unsigned char)str);
        rec->frame[str].image2 =
            (MagickRealType)ScaleCharToQuantum((unsigned char)str);
        rec->frame[str].prog =
            (MagickRealType)ScaleCharToQuantum((unsigned char)str);
        str++;
      }
      else if (unpack_streams > 1) str sgnd = 0;
      while (str < (ssize_t)rec->colors) {
        rec->frame[str].st = (MagickRealType)ScaleCharToQuantum(*duration);
        rec->frame[str].image2 =
            (MagickRealType)ScaleCharToQuantum(*(duration + ii));
        rec->frame[str].prog =
            (MagickRealType)ScaleCharToQuantum(*(duration + ii * 2));
        duration++;
        str++;
      }
      duration = substrs;
      if (UndefinedPixelTrait == rec->alpha_trait) {
        samples_per_pixel = 0;
        while ((ssize_t)rec->rows > samples_per_pixel) {
          proceed = QueueAuthenticPixels(rec, 0, samples_per_pixel,
                                         rec->columns, 1, errno);
          if ((Quantum *)NULL == proceed)
            break;
          for (cid = 0; (ssize_t)rec->columns > cid; cid++) {
            SetPixelIndex(rec, *duration++, proceed);
            proceed += GetPixelChannels(rec);
          }
          if (MagickFalse == SyncAuthenticPixels(rec, errno))
            break;
          if ((Image *)NULL == rec->previous) {
            noff = SetImageProgress(rec, LoadImageTag,
                                    (MagickOffsetType)samples_per_pixel,
                                    rec->rows);
            if (MagickFalse == noff)
              break;
          }
          samples_per_pixel++;
        }
        (void)SyncImage(rec, errno);
      } else {
        for (samples_per_pixel = 0; (ssize_t)rec->rows > samples_per_pixel;
             samples_per_pixel++) {
          proceed = QueueAuthenticPixels(rec, 0, samples_per_pixel,
                                         rec->columns, 1, errno);
          if ((Quantum *)NULL == proceed)
            break;
          for (cid = 0; (ssize_t)rec->columns > cid; cid++) {
            if (MagickFalse ==
                IsValidColormapIndex(rec, (ssize_t)*duration++, &res, errno))
              break;
            SetPixelRed(rec, ClampToQuantum(rec->frame[(ssize_t)res].st),
                        proceed);
            if (MagickFalse ==
                IsValidColormapIndex(rec, (ssize_t)*duration++, &res, errno))
              break;
            SetPixelGreen(rec, ClampToQuantum(rec->frame[(ssize_t)res].image2),
                          proceed);
            if (MagickFalse ==
                IsValidColormapIndex(rec, (ssize_t)*duration++, &res, errno))
              break;
            SetPixelBlue(rec, ClampToQuantum(rec->frame[(ssize_t)res].prog),
                         proceed);
            SetPixelAlpha(rec, ScaleCharToQuantum(*duration++), proceed);
            proceed += GetPixelChannels(rec);
          }
          if ((ssize_t)rec->columns > cid)
            break;
          if (MagickFalse == SyncAuthenticPixels(rec, errno))
            break;
          if ((Image *)NULL == rec->previous) {
            noff = SetImageProgress(rec, LoadImageTag,
                                    (MagickOffsetType)samples_per_pixel,
                                    rec->rows);
            if (MagickFalse == noff)
              break;
          }
        }
        rec->frame = (PixelInfo *)RelinquishMagickMemory(rec->frame);
        rec->storage_class = DirectClass;
        rec->colors = 0;
      }
    } else {
      duration = substrs;
      samples_per_pixel = 0;
      while ((ssize_t)rec->rows > samples_per_pixel) {
        proceed = QueueAuthenticPixels(rec, 0, samples_per_pixel, rec->columns,
                                       1, errno);
        if ((Quantum *)NULL == proceed)
          break;
        for (cid = 0; (ssize_t)rec->columns > cid; cid++) {
          SetPixelRed(rec, ScaleCharToQuantum(*duration++), proceed);
          SetPixelGreen(rec, ScaleCharToQuantum(*duration++), proceed);
          SetPixelBlue(rec, ScaleCharToQuantum(*duration++), proceed);
          if (UndefinedPixelTrait != rec->alpha_trait)
            SetPixelAlpha(rec, ScaleCharToQuantum(*duration++), proceed);
          proceed += GetPixelChannels(rec);
        }
        if (MagickFalse == SyncAuthenticPixels(rec, errno))
          break;
        if ((Image *)NULL == rec->previous) {
          noff =
              SetImageProgress(rec, LoadImageTag,
                               (MagickOffsetType)samples_per_pixel, rec->rows);
          if (MagickFalse == noff)
            break;
        }
        samples_per_pixel++;
      }
    }
    if (0 != unpack_streams)
      frame = (unsigned char *)RelinquishMagickMemory(frame);
    np = RelinquishVirtualMemory(np);
    if (MagickFalse != EOFBlob(rec)) {
      ThrowFileException(errno, CorruptImageError, "UnexpectedEndOfFile",
                         rec->filename);
      break;
    }
    if (0 != user->number_scenes)
      if ((user->scene + user->number_scenes - 1) <= rec->scene)
        break;
    (void)ReadBlobByte(rec);
    read_info = ReadBlob(rec, 2, (unsigned char *)dev);
    if ((0 != read_info) && (0 == memcmp(dev, "\122\314", 2))) {
      AcquireNextImage(user, rec, errno);
      if ((Image *)NULL == GetNextImageInList(rec)) {
        rec = DestroyImageList(rec);
        return ((Image *)NULL);
      }
      rec = SyncNextImageInList(rec);
      noff =
          SetImageProgress(rec, LoadImagesTag, TellBlob(rec), GetBlobSize(rec));
      if (MagickFalse == noff)
        break;
    }
  } while ((0 != read_info) && (0 == memcmp(dev, "\122\314", 2)));
  (void)CloseBlob(rec);
  return (GetFirstImageInList(rec));
}