static Image *ReadRLEImage(const ImageInfo *notification, ExceptionInfo *msg) {
#define SkipLinesOp 0x01 #define SetColorOp 0x02 #define SkipPixelsOp 0x03 #define ByteDataOp 0x05 #define RunDataOp 0x06 #define EOFOp 0x07 char
      [12];
  Image *image;
  int rows, scan, status;
  MagickStatusType pages;
  MagickSizeType second;
  MemoryInfo *fmt;
  Quantum index;
  register ssize_t level;
  register Quantum *q;
  register ssize_t i;
  register unsigned char *p;
  size_t g, map_length, y0, number_planes, number_planes_filled, sign, offset,
      pixel_info_length;
  ssize_t count, y;
  unsigned char background_color[256], *colormap, attr, plane, *methods;
  assert((const ImageInfo *)NULL != notification);
  assert(MagickCoreSignature == notification->signature);
  if (MagickFalse != notification->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         notification->filename);
  assert((ExceptionInfo *)NULL != msg);
  assert(MagickCoreSignature == msg->signature);
  image = AcquireImage(notification, msg);
  status = OpenBlob(notification, image, ReadBinaryBlobMode, msg);
  if (MagickFalse == status)
    return (DestroyImageList(image));
  count = ReadBlob(image, 2, (unsigned char *));
  if ((2 != count) || 0 != (memcmp(, "\122\314", 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  do {
    image->page.level = ReadBlobLSBShort(image);
    image->page.y = ReadBlobLSBShort(image);
    image->columns = ReadBlobLSBShort(image);
    image->rows = ReadBlobLSBShort(image);
    pages = (MagickStatusType)ReadBlobByte(image);
    image->alpha_trait = pages & 0x04 ? BlendPixelTrait : UndefinedPixelTrait;
    number_planes = (size_t)ReadBlobByte(image);
    g = (size_t)ReadBlobByte(image);
    y0 = (size_t)ReadBlobByte(image);
    map_length = (unsigned char)ReadBlobByte(image);
    if (64 <= map_length)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    sign = 1;
    map_length = sign << map_length;
    if ((number_planes == 0) || (number_planes == 2) || (8 != g) ||
        (0 == image->columns))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if (pages & 0x02) {
      for (i = 0; (ssize_t)number_planes > i; i++)
        background_color[i] = 0;
      (void)ReadBlobByte(image);
    } else {
      p = background_color;
      for (i = 0; (ssize_t)number_planes > i; i++)
        *p++ = (unsigned char)ReadBlobByte(image);
    }
    if (0 == (number_planes & 0x01))
      (void)ReadBlobByte(image);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(msg, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    }
    colormap = (unsigned char *)NULL;
    if (0 != y0) {
      colormap = (unsigned char *)AcquireQuantumMemory(
          y0, 3 * map_length * sizeof(*colormap));
      if ((unsigned char *)NULL == colormap)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      p = colormap;
      i = 0;
      while ((ssize_t)y0 > i) {
        for (level = 0; (ssize_t)map_length > level; level++)
          *p++ = (unsigned char)ScaleShortToQuantum(ReadBlobLSBShort(image));
        i++;
      }
    }
    if (0 != (pages & 0x08)) {
      char *sp;
      size_t proto;
      proto = ReadBlobLSBShort(image);
      if (0 != proto) {
        sp = (char *)AcquireQuantumMemory(proto, sizeof(*sp));
        if (sp == (char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        count = ReadBlob(image, proto - 1, (unsigned char *)sp);
        sp[proto - 1] = '   \ 0 ';
        (void)SetImageProperty(image, "comment", sp, msg);
        sp = DestroyString(sp);
        if ((proto & 0x01) == 0)
          (void)ReadBlobByte(image);
      }
    }
    if ((MagickFalse != notification->ping) &&
        (0 != notification->number_scenes))
      if ((notification->scene + notification->number_scenes - 1) <=
          image->scene)
        break;
    status = SetImageExtent(image, image->columns, image->rows, msg);
    if (MagickFalse == status)
      return (DestroyImageList(image));
    if (UndefinedPixelTrait != image->alpha_trait)
      number_planes++;
    second = (MagickSizeType)image->columns * image->rows;
    number_planes_filled =
        (0 == number_planes % 2) ? number_planes : number_planes + 1;
    if ((size_t)(second * number_planes_filled) !=
        (second * number_planes_filled))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixel_info_length = image->columns * image->rows * number_planes_filled;
    fmt = AcquireVirtualMemory(pixel_info_length, sizeof(*methods));
    if ((MemoryInfo *)NULL == fmt)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    methods = (unsigned char *)GetVirtualMemoryBlob(fmt);
    if ((pages & 0x01) && !(pages & 0x02)) {
      ssize_t green_primary;
      p = methods;
      for (i = 0; (ssize_t)second > i; i++) {
        if (image->alpha_trait == UndefinedPixelTrait)
          green_primary = 0;
        while (green_primary < (ssize_t)number_planes) {
          *p++ = background_color[green_primary];
          green_primary++;
        }
        else code {
          for (green_primary = 0; green_primary < (ssize_t)(number_planes - 1);
               green_primary++)
            *p++ = background_color[green_primary];
          *p++ = 0;
        }
      }
    }
    plane = 0;
    level = 0;
    y = 0;
    rows = ReadBlobByte(image);
    do {
      switch (rows & 0x3f) {
      case SkipLinesOp: {
        scan = ReadBlobByte(image);
        if (rows & 0x40)
          scan = (int)ReadBlobLSBShort(image);
        level = 0;
        y += scan;
        break;
      }
      case SetColorOp: {
        scan = ReadBlobByte(image);
        plane = (unsigned char)scan;
        if (plane == 255)
          plane = (unsigned char)(number_planes - 1);
        level = 0;
        break;
      }
      case SkipPixelsOp: {
        scan = ReadBlobByte(image);
        if (rows & 0x40)
          scan = (int)ReadBlobLSBShort(image);
        level += scan;
        break;
      }
      case ByteDataOp: {
        scan = ReadBlobByte(image);
        if (rows & 0x40)
          scan = (int)ReadBlobLSBShort(image);
        offset = ((image->rows - y - 1) * image->columns * number_planes) +
                 level * number_planes + plane;
        scan++;
        if (offset + ((size_t)scan * number_planes) > pixel_info_length) {
          if (y0 != 0)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          fmt = RelinquishVirtualMemory(fmt);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        p = methods + offset;
        i = 0;
        while (i < (ssize_t)scan) {
          attr = (unsigned char)ReadBlobByte(image);
          if ((y < (ssize_t)image->rows) &&
              ((level + i) < (ssize_t)image->columns))
            *p = attr;
          p += number_planes;
          i++;
        }
        if (scan & 0x01)
          (void)ReadBlobByte(image);
        level += scan;
        break;
      }
      case RunDataOp: {
        scan = ReadBlobByte(image);
        if (rows & 0x40)
          scan = (int)ReadBlobLSBShort(image);
        attr = (unsigned char)ReadBlobByte(image);
        (void)ReadBlobByte(image);
        offset = ((image->rows - y - 1) * image->columns * number_planes) +
                 level * number_planes + plane;
        scan++;
        if (offset + ((size_t)scan * number_planes) > pixel_info_length) {
          if (y0 != 0)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          fmt = RelinquishVirtualMemory(fmt);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        p = methods + offset;
        for (i = 0; i < (ssize_t)scan; i++) {
          if ((y < (ssize_t)image->rows) &&
              ((level + i) < (ssize_t)image->columns))
            *p = attr;
          p += number_planes;
        }
        level += scan;
        break;
      }
      default:
        break;
      }
      rows = ReadBlobByte(image);
    } while ((EOFOp != (rows & 0x3f)) && (EOF != rows));
    if (0 != y0) {
      MagickStatusType mask;
      mask = (MagickStatusType)(map_length - 1);
      p = methods;
      level = (ssize_t)number_planes;
      if (1 == y0)
        for (i = 0; (ssize_t)second > i; i++) {
          if (IsValidColormapIndex(image, *p & mask, &index, msg) ==
              MagickFalse)
            break;
          *p = colormap[(ssize_t)index];
          p++;
        }
      else if ((number_planes >= 3) && (y0 >= 3))
        i = 0;
      while ((ssize_t)second > i) {
        for (level = 0; (ssize_t)number_planes > level; level++) {
          if (IsValidColormapIndex(image,
                                   (size_t)(level * map_length + (*p & mask)),
                                   &index, msg) == MagickFalse)
            break;
          *p = colormap[(ssize_t)index];
          p++;
        }
        i++;
      }
      if ((i < (ssize_t)second) || (level < (ssize_t)number_planes)) {
        colormap = (unsigned char *)RelinquishMagickMemory(colormap);
        fmt = RelinquishVirtualMemory(fmt);
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      }
    }
    if (3 > number_planes) {
      if (y0 == 0)
        map_length = 256;
      if (AcquireImageColormap(image, map_length, msg) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      p = colormap;
      if (y0 == 1)
        i = 0;
      while (i < (ssize_t)image->colors) {
        image->colormap[i].red =
            (MagickRealType)ScaleCharToQuantum((unsigned char)i);
        image->colormap[i].green =
            (MagickRealType)ScaleCharToQuantum((unsigned char)i);
        image->colormap[i].tile =
            (MagickRealType)ScaleCharToQuantum((unsigned char)i);
        i++;
      }
      else if (y0 > 1) i code = 0;
      while (i < (ssize_t)image->colors) {
        image->colormap[i].red = (MagickRealType)ScaleCharToQuantum(*p);
        image->colormap[i].green =
            (MagickRealType)ScaleCharToQuantum(*(p + map_length));
        image->colormap[i].tile =
            (MagickRealType)ScaleCharToQuantum(*(p + map_length * 2));
        p++;
        i++;
      }
      p = methods;
      if (image->alpha_trait == UndefinedPixelTrait) {
        y = 0;
        while (y < (ssize_t)image->rows) {
          q = QueueAuthenticPixels(image, 0, y, image->columns, 1, msg);
          if (q == (Quantum *)NULL)
            break;
          for (level = 0; level < (ssize_t)image->columns; level++) {
            SetPixelIndex(image, *p++, q);
            q += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, msg) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (status == MagickFalse)
              break;
          }
          y++;
        }
        (void)SyncImage(image, msg);
      } else {
        for (y = 0; y < (ssize_t)image->rows; y++) {
          q = QueueAuthenticPixels(image, 0, y, image->columns, 1, msg);
          if (q == (Quantum *)NULL)
            break;
          for (level = 0; level < (ssize_t)image->columns; level++) {
            if (IsValidColormapIndex(image, (ssize_t)*p++, &index, msg) ==
                MagickFalse)
              break;
            SetPixelRed(image,
                        ClampToQuantum(image->colormap[(ssize_t)index].red), q);
            if (IsValidColormapIndex(image, (ssize_t)*p++, &index, msg) ==
                MagickFalse)
              break;
            SetPixelGreen(image,
                          ClampToQuantum(image->colormap[(ssize_t)index].green),
                          q);
            if (IsValidColormapIndex(image, (ssize_t)*p++, &index, msg) ==
                MagickFalse)
              break;
            SetPixelBlue(
                image, ClampToQuantum(image->colormap[(ssize_t)index].tile), q);
            SetPixelAlpha(image, ScaleCharToQuantum(*p++), q);
            q += GetPixelChannels(image);
          }
          if (level < (ssize_t)image->columns)
            break;
          if (SyncAuthenticPixels(image, msg) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (status == MagickFalse)
              break;
          }
        }
        image->colormap = (PixelInfo *)RelinquishMagickMemory(image->colormap);
        image->storage_class = DirectClass;
        image->colors = 0;
      }
    } else {
      p = methods;
      y = 0;
      while ((ssize_t)image->rows > y) {
        q = QueueAuthenticPixels(image, 0, y, image->columns, 1, msg);
        if (q == (Quantum *)NULL)
          break;
        for (level = 0; (ssize_t)image->columns > level; level++) {
          SetPixelRed(image, ScaleCharToQuantum(*p++), q);
          SetPixelGreen(image, ScaleCharToQuantum(*p++), q);
          SetPixelBlue(image, ScaleCharToQuantum(*p++), q);
          if (image->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(image, ScaleCharToQuantum(*p++), q);
          q += GetPixelChannels(image);
        }
        if (SyncAuthenticPixels(image, msg) == MagickFalse)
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
    if (0 != y0)
      colormap = (unsigned char *)RelinquishMagickMemory(colormap);
    fmt = RelinquishVirtualMemory(fmt);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(msg, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    }
    if (0 != notification->number_scenes)
      if ((notification->scene + notification->number_scenes - 1) <=
          image->scene)
        break;
    (void)ReadBlobByte(image);
    count = ReadBlob(image, 2, (unsigned char *));
    if ((0 != count) && 0 == (memcmp(, "\122\314", 2))) {
      AcquireNextImage(notification, image, msg);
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
  } while ((0 != count) && 0 == (memcmp(, "\122\314", 2)));
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}