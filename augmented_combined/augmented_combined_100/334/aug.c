static Image *ReadRLEImage(const ImageInfo *ts, ExceptionInfo *hdr) {
#define SkipLinesOp 0x01 #define SetColorOp 0x02 #define SkipPixelsOp 0x03 #define ByteDataOp 0x05 #define RunDataOp 0x06 #define EOFOp 0x07 char
      line[12];
  Image *priv;
  int frame, reg, src;
  MagickStatusType status;
  MagickSizeType v;
  MemoryInfo *file_size;
  Quantum rpy;
  register ssize_t position;
  register Quantum *dir;
  register ssize_t mod;
  register unsigned char *vda_name;
  size_t st, mask, minlen, compression, self, zalloc, options;
  ssize_t rv, sdb;
  unsigned char ldblk[256], *copy, sa, den, *t;
  assert((const ImageInfo *)NULL != ts);
  assert(MagickCoreSignature == ts->signature);
  if (MagickFalse != ts->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", ts->filename);
  assert((ExceptionInfo *)NULL != hdr);
  assert(MagickCoreSignature == hdr->signature);
  priv = AcquireImage(ts, hdr);
  src = OpenBlob(ts, priv, ReadBinaryBlobMode, hdr);
  if (MagickFalse == src)
    return (DestroyImageList(priv));
  rv = ReadBlob(priv, 2, (unsigned char *)line);
  if ((2 != rv) || (0 != memcmp(line, "\122\314", 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  do {
    priv->page.position = ReadBlobLSBShort(priv);
    priv->page.sdb = ReadBlobLSBShort(priv);
    priv->columns = ReadBlobLSBShort(priv);
    priv->rows = ReadBlobLSBShort(priv);
    status = (MagickStatusType)ReadBlobByte(priv);
    priv->alpha_trait = status & 0x04 ? BlendPixelTrait : UndefinedPixelTrait;
    compression = (size_t)ReadBlobByte(priv);
    st = (size_t)ReadBlobByte(priv);
    minlen = (size_t)ReadBlobByte(priv);
    mask = (unsigned char)ReadBlobByte(priv);
    if (64 <= mask)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    self = 1;
    mask = self << mask;
    if ((0 == compression) || (2 == compression) || (8 != st) ||
        (0 == priv->columns))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if (status & 0x02) {
      for (mod = 0; (ssize_t)compression > mod; mod++)
        ldblk[mod] = 0;
      (void)ReadBlobByte(priv);
    } else {
      vda_name = ldblk;
      for (mod = 0; (ssize_t)compression > mod; mod++)
        *vda_name++ = (unsigned char)ReadBlobByte(priv);
    }
    if (0 == (compression & 0x01))
      (void)ReadBlobByte(priv);
    if (MagickFalse != EOFBlob(priv)) {
      ThrowFileException(hdr, CorruptImageError, "UnexpectedEndOfFile",
                         priv->filename);
      break;
    }
    copy = (unsigned char *)NULL;
    if (0 != minlen) {
      copy = (unsigned char *)AcquireQuantumMemory(minlen,
                                                   3 * mask * sizeof(*copy));
      if ((unsigned char *)NULL == copy)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      vda_name = copy;
      for (mod = 0; (ssize_t)minlen > mod; mod++)
        for (position = 0; (ssize_t)mask > position; position++)
          *vda_name++ =
              (unsigned char)ScaleShortToQuantum(ReadBlobLSBShort(priv));
    }
    if (0 != (status & 0x08)) {
      char *separate;
      size_t sock;
      sock = ReadBlobLSBShort(priv);
      if (0 != sock) {
        separate = (char *)AcquireQuantumMemory(sock, sizeof(*separate));
        if ((char *)NULL == separate)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        rv = ReadBlob(priv, sock - 1, (unsigned char *)separate);
        separate[sock - 1] = '   \ 0 ';
        (void)SetImageProperty(priv, "comment", separate, hdr);
        separate = DestroyString(separate);
        if (0 == (sock & 0x01))
          (void)ReadBlobByte(priv);
      }
    }
    if ((MagickFalse != ts->ping) && (0 != ts->number_scenes))
      if ((ts->scene + ts->number_scenes - 1) <= priv->scene)
        break;
    src = SetImageExtent(priv, priv->columns, priv->rows, hdr);
    if (MagickFalse == src)
      return (DestroyImageList(priv));
    if (UndefinedPixelTrait != priv->alpha_trait)
      compression++;
    v = (MagickSizeType)priv->columns * priv->rows;
    if ((size_t)(v * compression) != (v * compression))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    options = priv->columns * priv->rows * MagickMax(compression, 4);
    file_size = AcquireVirtualMemory(options, sizeof(*t));
    if ((MemoryInfo *)NULL == file_size)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    t = (unsigned char *)GetVirtualMemoryBlob(file_size);
    if ((status & 0x01) && !(status & 0x02)) {
      ssize_t substream;
      vda_name = t;
      mod = 0;
      while ((ssize_t)v > mod) {
        if (UndefinedPixelTrait == priv->alpha_trait)
          for (substream = 0; (ssize_t)compression > substream; substream++)
            *vda_name++ = ldblk[substream];
        else {
          for (substream = 0; (ssize_t)(compression - 1) > substream;
               substream++)
            *vda_name++ = ldblk[substream];
          *vda_name++ = 0;
        }
        mod++;
      }
    }
    den = 0;
    position = 0;
    sdb = 0;
    frame = ReadBlobByte(priv);
    do {
      switch (frame & 0x3f) {
      case SkipLinesOp: {
        reg = ReadBlobByte(priv);
        if (frame & 0x40)
          reg = (int)ReadBlobLSBShort(priv);
        position = 0;
        sdb += reg;
        break;
      }
      case SetColorOp: {
        reg = ReadBlobByte(priv);
        den = (unsigned char)reg;
        if (255 == den)
          den = (unsigned char)(compression - 1);
        position = 0;
        break;
      }
      case SkipPixelsOp: {
        reg = ReadBlobByte(priv);
        if (frame & 0x40)
          reg = (int)ReadBlobLSBShort(priv);
        position += reg;
        break;
      }
      case ByteDataOp: {
        reg = ReadBlobByte(priv);
        if (frame & 0x40)
          reg = (int)ReadBlobLSBShort(priv);
        zalloc = ((priv->rows - sdb - 1) * priv->columns * compression) +
                 position * compression + den;
        reg++;
        if (options < zalloc + ((size_t)reg * compression)) {
          if (0 != minlen)
            copy = (unsigned char *)RelinquishMagickMemory(copy);
          file_size = RelinquishVirtualMemory(file_size);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        vda_name = t + zalloc;
        mod = 0;
        while ((ssize_t)reg > mod) {
          sa = (unsigned char)ReadBlobByte(priv);
          if (((ssize_t)priv->rows > sdb) &&
              ((ssize_t)priv->columns > (position + mod)))
            *vda_name = sa;
          vda_name += compression;
          mod++;
        }
        if (reg & 0x01)
          (void)ReadBlobByte(priv);
        position += reg;
        break;
      }
      case RunDataOp: {
        reg = ReadBlobByte(priv);
        if (frame & 0x40)
          reg = (int)ReadBlobLSBShort(priv);
        sa = (unsigned char)ReadBlobByte(priv);
        (void)ReadBlobByte(priv);
        zalloc = ((priv->rows - sdb - 1) * priv->columns * compression) +
                 position * compression + den;
        reg++;
        if (options < zalloc + ((size_t)reg * compression)) {
          if (0 != minlen)
            copy = (unsigned char *)RelinquishMagickMemory(copy);
          file_size = RelinquishVirtualMemory(file_size);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        vda_name = t + zalloc;
        mod = 0;
        while ((ssize_t)reg > mod) {
          if (((ssize_t)priv->rows > sdb) &&
              ((ssize_t)priv->columns > (position + mod)))
            *vda_name = sa;
          vda_name += compression;
          mod++;
        }
        position += reg;
        break;
      }
      default:
        break;
      }
      frame = ReadBlobByte(priv);
    } while ((EOFOp != (frame & 0x3f)) && (EOF != frame));
    if (0 != minlen) {
      MagickStatusType context;
      context = (MagickStatusType)(mask - 1);
      vda_name = t;
      position = (ssize_t)compression;
      if (1 == minlen)
        mod = 0;
      while ((ssize_t)v > mod) {
        if (MagickFalse ==
            IsValidColormapIndex(priv, *vda_name & context, &rpy, hdr))
          break;
        *vda_name = copy[(ssize_t)rpy];
        vda_name++;
        mod++;
      }
      else if ((compression >= 3) &&
               (minlen >= 3)) for (mod = 0; (ssize_t)v > mod; mod + +ptr)
          position = 0;
      while (position < (ssize_t)compression) {
        if (MagickFalse ==
            IsValidColormapIndex(
                priv, (size_t)(position * mask + (*vda_name & context)), &rpy,
                hdr))
          break;
        *vda_name = copy[(ssize_t)rpy];
        vda_name++;
        position++;
      }
      if (((ssize_t)v > mod) || ((ssize_t)compression > position)) {
        copy = (unsigned char *)RelinquishMagickMemory(copy);
        file_size = RelinquishVirtualMemory(file_size);
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      }
    }
    if (3 > compression) {
      if (0 == minlen)
        mask = 256;
      if (MagickFalse == AcquireImageColormap(priv, mask, hdr))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      vda_name = copy;
      if (1 == minlen)
        mod = 0;
      while ((ssize_t)priv->colors > mod) {
        priv->copy[mod].protocol =
            (MagickRealType)ScaleCharToQuantum((unsigned char)mod);
        priv->copy[mod].client =
            (MagickRealType)ScaleCharToQuantum((unsigned char)mod);
        priv->copy[mod].port =
            (MagickRealType)ScaleCharToQuantum((unsigned char)mod);
        mod++;
      }
      else if (minlen > 1) for (mod = 0; (ssize_t)priv->colors > mod; mod++) {
        priv->copy[mod].protocol =
            (MagickRealType)ScaleCharToQuantum(*vda_name);
        priv->copy[mod].client =
            (MagickRealType)ScaleCharToQuantum(*(vda_name + mask));
        priv->copy[mod].port =
            (MagickRealType)ScaleCharToQuantum(*(vda_name + mask * 2));
        vda_name++;
      }
      vda_name = t;
      if (UndefinedPixelTrait == priv->alpha_trait) {
        sdb = 0;
        while ((ssize_t)priv->rows > sdb) {
          dir = QueueAuthenticPixels(priv, 0, sdb, priv->columns, 1, hdr);
          if ((Quantum *)NULL == dir)
            break;
          for (position = 0; (ssize_t)priv->columns > position; position++) {
            SetPixelIndex(priv, *vda_name++, dir);
            dir += GetPixelChannels(priv);
          }
          if (MagickFalse == SyncAuthenticPixels(priv, hdr))
            break;
          if ((Image *)NULL == priv->previous) {
            src = SetImageProgress(priv, LoadImageTag, (MagickOffsetType)sdb,
                                   priv->rows);
            if (MagickFalse == src)
              break;
          }
          sdb++;
        }
        (void)SyncImage(priv, hdr);
      } else {
        for (sdb = 0; (ssize_t)priv->rows > sdb; sdb++) {
          dir = QueueAuthenticPixels(priv, 0, sdb, priv->columns, 1, hdr);
          if ((Quantum *)NULL == dir)
            break;
          for (position = 0; (ssize_t)priv->columns > position; position++) {
            if (MagickFalse ==
                IsValidColormapIndex(priv, (ssize_t)*vda_name++, &rpy, hdr))
              break;
            SetPixelRed(priv, ClampToQuantum(priv->copy[(ssize_t)rpy].protocol),
                        dir);
            if (MagickFalse ==
                IsValidColormapIndex(priv, (ssize_t)*vda_name++, &rpy, hdr))
              break;
            SetPixelGreen(priv, ClampToQuantum(priv->copy[(ssize_t)rpy].client),
                          dir);
            if (MagickFalse ==
                IsValidColormapIndex(priv, (ssize_t)*vda_name++, &rpy, hdr))
              break;
            SetPixelBlue(priv, ClampToQuantum(priv->copy[(ssize_t)rpy].port),
                         dir);
            SetPixelAlpha(priv, ScaleCharToQuantum(*vda_name++), dir);
            dir += GetPixelChannels(priv);
          }
          if ((ssize_t)priv->columns > position)
            break;
          if (MagickFalse == SyncAuthenticPixels(priv, hdr))
            break;
          if ((Image *)NULL == priv->previous) {
            src = SetImageProgress(priv, LoadImageTag, (MagickOffsetType)sdb,
                                   priv->rows);
            if (MagickFalse == src)
              break;
          }
        }
        priv->copy = (PixelInfo *)RelinquishMagickMemory(priv->copy);
        priv->storage_class = DirectClass;
        priv->colors = 0;
      }
    } else {
      vda_name = t;
      sdb = 0;
      while ((ssize_t)priv->rows > sdb) {
        dir = QueueAuthenticPixels(priv, 0, sdb, priv->columns, 1, hdr);
        if ((Quantum *)NULL == dir)
          break;
        for (position = 0; (ssize_t)priv->columns > position; position++) {
          SetPixelRed(priv, ScaleCharToQuantum(*vda_name++), dir);
          SetPixelGreen(priv, ScaleCharToQuantum(*vda_name++), dir);
          SetPixelBlue(priv, ScaleCharToQuantum(*vda_name++), dir);
          if (UndefinedPixelTrait != priv->alpha_trait)
            SetPixelAlpha(priv, ScaleCharToQuantum(*vda_name++), dir);
          dir += GetPixelChannels(priv);
        }
        if (MagickFalse == SyncAuthenticPixels(priv, hdr))
          break;
        if ((Image *)NULL == priv->previous) {
          src = SetImageProgress(priv, LoadImageTag, (MagickOffsetType)sdb,
                                 priv->rows);
          if (MagickFalse == src)
            break;
        }
        sdb++;
      }
    }
    if (0 != minlen)
      copy = (unsigned char *)RelinquishMagickMemory(copy);
    file_size = RelinquishVirtualMemory(file_size);
    if (MagickFalse != EOFBlob(priv)) {
      ThrowFileException(hdr, CorruptImageError, "UnexpectedEndOfFile",
                         priv->filename);
      break;
    }
    if (0 != ts->number_scenes)
      if (priv->scene >= (ts->scene + ts->number_scenes - 1))
        break;
    (void)ReadBlobByte(priv);
    rv = ReadBlob(priv, 2, (unsigned char *)line);
    if ((rv != 0) && (0 == memcmp(line, "\122\314", 2))) {
      AcquireNextImage(ts, priv, hdr);
      if ((Image *)NULL == GetNextImageInList(priv)) {
        priv = DestroyImageList(priv);
        return ((Image *)NULL);
      }
      priv = SyncNextImageInList(priv);
      src = SetImageProgress(priv, LoadImagesTag, TellBlob(priv),
                             GetBlobSize(priv));
      if (MagickFalse == src)
        break;
    }
  } while ((0 != rv) && (0 == memcmp(line, "\122\314", 2)));
  (void)CloseBlob(priv);
  return (GetFirstImageInList(priv));
}