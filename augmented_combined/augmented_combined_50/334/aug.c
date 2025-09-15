static Image *ReadRLEImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
#define SkipLinesOp 0x01 #define SetColorOp 0x02 #define SkipPixelsOp 0x03 #define ByteDataOp 0x05 #define RunDataOp 0x06 #define EOFOp 0x07 char
      magick[12];
  Image *request;
  int opcode, fmt, status;
  MagickStatusType proceed;
  MagickSizeType number_pixels;
  MemoryInfo *pixel_info;
  Quantum index;
  register ssize_t nibble;
  register Quantum *unknown3;
  register ssize_t pid;
  register unsigned char *offset;
  size_t ldblk, green_primary, string, number_planes, one, max_value, retval;
  ssize_t magic, y;
  unsigned char resp_buftype[256], *colormap, mask, w, *pixels;
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  request = AcquireImage(image_info, exception);
  status = OpenBlob(image_info, request, ReadBinaryBlobMode, exception);
  if (MagickFalse == status)
    return (DestroyImageList(request));
  magic = ReadBlob(request, 2, (unsigned char *)magick);
  if ((2 != magic) || (0 != memcmp(magick, "\122\314", 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  do {
    request->page.nibble = ReadBlobLSBShort(request);
    request->page.y = ReadBlobLSBShort(request);
    request->columns = ReadBlobLSBShort(request);
    request->rows = ReadBlobLSBShort(request);
    proceed = (MagickStatusType)ReadBlobByte(request);
    request->alpha_trait =
        proceed & 0x04 ? BlendPixelTrait : UndefinedPixelTrait;
    number_planes = (size_t)ReadBlobByte(request);
    ldblk = (size_t)ReadBlobByte(request);
    string = (size_t)ReadBlobByte(request);
    green_primary = (unsigned char)ReadBlobByte(request);
    if (64 <= green_primary)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    one = 1;
    green_primary = one << green_primary;
    if ((number_planes == 0) || (number_planes == 2) || (8 != ldblk) ||
        (0 == request->columns))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if (proceed & 0x02) {
      for (pid = 0; (ssize_t)number_planes > pid; pid++)
        resp_buftype[pid] = 0;
      (void)ReadBlobByte(request);
    } else {
      offset = resp_buftype;
      for (pid = 0; (ssize_t)number_planes > pid; pid++)
        *offset++ = (unsigned char)ReadBlobByte(request);
    }
    if (0 == (number_planes & 0x01))
      (void)ReadBlobByte(request);
    if (MagickFalse != EOFBlob(request)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         request->filename);
      break;
    }
    colormap = (unsigned char *)NULL;
    if (0 != string) {
      colormap = (unsigned char *)AcquireQuantumMemory(
          string, 3 * green_primary * sizeof(*colormap));
      if ((unsigned char *)NULL == colormap)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      offset = colormap;
      for (pid = 0; (ssize_t)string > pid; pid++)
        for (nibble = 0; (ssize_t)green_primary > nibble; nibble++)
          *offset++ =
              (unsigned char)ScaleShortToQuantum(ReadBlobLSBShort(request));
    }
    if (0 != (proceed & 0x08)) {
      char *handle;
      size_t length;
      length = ReadBlobLSBShort(request);
      if (0 != length) {
        handle = (char *)AcquireQuantumMemory(length, sizeof(*handle));
        if (handle == (char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        magic = ReadBlob(request, length - 1, (unsigned char *)handle);
        handle[length - 1] = '   \ 0 ';
        (void)SetImageProperty(request, "comment", handle, exception);
        handle = DestroyString(handle);
        if ((length & 0x01) == 0)
          (void)ReadBlobByte(request);
      }
    }
    if ((MagickFalse != image_info->ping) && (0 != image_info->number_scenes))
      if ((image_info->scene + image_info->number_scenes - 1) <= request->scene)
        break;
    status =
        SetImageExtent(request, request->columns, request->rows, exception);
    if (MagickFalse == status)
      return (DestroyImageList(request));
    if (UndefinedPixelTrait != request->alpha_trait)
      number_planes++;
    number_pixels = (MagickSizeType)request->columns * request->rows;
    if ((size_t)(number_pixels * number_planes) !=
        (number_pixels * number_planes))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    retval = request->columns * request->rows * MagickMax(number_planes, 4);
    pixel_info = AcquireVirtualMemory(retval, sizeof(*pixels));
    if ((MemoryInfo *)NULL == pixel_info)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixels = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    if ((proceed & 0x01) && !(proceed & 0x02)) {
      ssize_t src;
      offset = pixels;
      pid = 0;
      while ((ssize_t)number_pixels > pid) {
        if (request->alpha_trait == UndefinedPixelTrait)
          for (src = 0; src < (ssize_t)number_planes; src++)
            *offset++ = resp_buftype[src];
        else {
          for (src = 0; src < (ssize_t)(number_planes - 1); src++)
            *offset++ = resp_buftype[src];
          *offset++ = 0;
        }
        pid++;
      }
    }
    w = 0;
    nibble = 0;
    y = 0;
    opcode = ReadBlobByte(request);
    do {
      switch (opcode & 0x3f) {
      case SkipLinesOp: {
        fmt = ReadBlobByte(request);
        if (opcode & 0x40)
          fmt = (int)ReadBlobLSBShort(request);
        nibble = 0;
        y += fmt;
        break;
      }
      case SetColorOp: {
        fmt = ReadBlobByte(request);
        w = (unsigned char)fmt;
        if (w == 255)
          w = (unsigned char)(number_planes - 1);
        nibble = 0;
        break;
      }
      case SkipPixelsOp: {
        fmt = ReadBlobByte(request);
        if (opcode & 0x40)
          fmt = (int)ReadBlobLSBShort(request);
        nibble += fmt;
        break;
      }
      case ByteDataOp: {
        fmt = ReadBlobByte(request);
        if (opcode & 0x40)
          fmt = (int)ReadBlobLSBShort(request);
        max_value =
            ((request->rows - y - 1) * request->columns * number_planes) +
            nibble * number_planes + w;
        fmt++;
        if (max_value + ((size_t)fmt * number_planes) > retval) {
          if (string != 0)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        offset = pixels + max_value;
        pid = 0;
        while (pid < (ssize_t)fmt) {
          mask = (unsigned char)ReadBlobByte(request);
          if ((y < (ssize_t)request->rows) &&
              ((nibble + pid) < (ssize_t)request->columns))
            *offset = mask;
          offset += number_planes;
          pid++;
        }
        if (fmt & 0x01)
          (void)ReadBlobByte(request);
        nibble += fmt;
        break;
      }
      case RunDataOp: {
        fmt = ReadBlobByte(request);
        if (opcode & 0x40)
          fmt = (int)ReadBlobLSBShort(request);
        mask = (unsigned char)ReadBlobByte(request);
        (void)ReadBlobByte(request);
        max_value =
            ((request->rows - y - 1) * request->columns * number_planes) +
            nibble * number_planes + w;
        fmt++;
        if (max_value + ((size_t)fmt * number_planes) > retval) {
          if (string != 0)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        offset = pixels + max_value;
        pid = 0;
        while (pid < (ssize_t)fmt) {
          if ((y < (ssize_t)request->rows) &&
              ((nibble + pid) < (ssize_t)request->columns))
            *offset = mask;
          offset += number_planes;
          pid++;
        }
        nibble += fmt;
        break;
      }
      default:
        break;
      }
      opcode = ReadBlobByte(request);
    } while ((EOFOp != (opcode & 0x3f)) && (EOF != opcode));
    if (0 != string) {
      MagickStatusType mask;
      mask = (MagickStatusType)(green_primary - 1);
      offset = pixels;
      nibble = (ssize_t)number_planes;
      if (1 == string)
        pid = 0;
      while ((ssize_t)number_pixels > pid) {
        if (IsValidColormapIndex(request, *offset & mask, &index, exception) ==
            MagickFalse)
          break;
        *offset = colormap[(ssize_t)index];
        offset++;
        pid++;
      }
      else if ((number_planes >= 3) &&
               (string >= 3)) for (pid = 0; (ssize_t)number_pixels > pid;
                                   pid + +) nibble = 0;
      while (nibble < (ssize_t)number_planes) {
        if (IsValidColormapIndex(
                request, (size_t)(nibble * green_primary + (*offset & mask)),
                &index, exception) == MagickFalse)
          break;
        *offset = colormap[(ssize_t)index];
        offset++;
        nibble++;
      }
      if ((pid < (ssize_t)number_pixels) || (nibble < (ssize_t)number_planes)) {
        colormap = (unsigned char *)RelinquishMagickMemory(colormap);
        pixel_info = RelinquishVirtualMemory(pixel_info);
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      }
    }
    if (3 > number_planes) {
      if (0 == string)
        green_primary = 256;
      if (MagickFalse ==
          AcquireImageColormap(request, green_primary, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      offset = colormap;
      if (string == 1)
        pid = 0;
      while (pid < (ssize_t)request->colors) {
        request->colormap[pid].e =
            (MagickRealType)ScaleCharToQuantum((unsigned char)pid);
        request->colormap[pid].green =
            (MagickRealType)ScaleCharToQuantum((unsigned char)pid);
        request->colormap[pid].blue =
            (MagickRealType)ScaleCharToQuantum((unsigned char)pid);
        pid++;
      }
      else if (string > 1) for (pid = 0; (ssize_t)request->colors > pid;
                                pid + +) {
        request->colormap[pid].e = (MagickRealType)ScaleCharToQuantum(*offset);
        request->colormap[pid].green =
            (MagickRealType)ScaleCharToQuantum(*(offset + green_primary));
        request->colormap[pid].blue =
            (MagickRealType)ScaleCharToQuantum(*(offset + green_primary * 2));
        offset++;
      }
      offset = pixels;
      if (request->alpha_trait == UndefinedPixelTrait) {
        y = 0;
        while (y < (ssize_t)request->rows) {
          unknown3 = QueueAuthenticPixels(request, 0, y, request->columns, 1,
                                          exception);
          if (unknown3 == (Quantum *)NULL)
            break;
          for (nibble = 0; nibble < (ssize_t)request->columns; nibble++) {
            SetPixelIndex(request, *offset++, unknown3);
            unknown3 += GetPixelChannels(request);
          }
          if (SyncAuthenticPixels(request, exception) == MagickFalse)
            break;
          if (request->previous == (Image *)NULL) {
            status = SetImageProgress(request, LoadImageTag,
                                      (MagickOffsetType)y, request->rows);
            if (status == MagickFalse)
              break;
          }
          y++;
        }
        (void)SyncImage(request, exception);
      } else {
        for (y = 0; y < (ssize_t)request->rows; y++) {
          unknown3 = QueueAuthenticPixels(request, 0, y, request->columns, 1,
                                          exception);
          if (unknown3 == (Quantum *)NULL)
            break;
          for (nibble = 0; nibble < (ssize_t)request->columns; nibble++) {
            if (IsValidColormapIndex(request, (ssize_t)*offset++, &index,
                                     exception) == MagickFalse)
              break;
            SetPixelRed(request,
                        ClampToQuantum(request->colormap[(ssize_t)index].e),
                        unknown3);
            if (IsValidColormapIndex(request, (ssize_t)*offset++, &index,
                                     exception) == MagickFalse)
              break;
            SetPixelGreen(
                request,
                ClampToQuantum(request->colormap[(ssize_t)index].green),
                unknown3);
            if (IsValidColormapIndex(request, (ssize_t)*offset++, &index,
                                     exception) == MagickFalse)
              break;
            SetPixelBlue(request,
                         ClampToQuantum(request->colormap[(ssize_t)index].blue),
                         unknown3);
            SetPixelAlpha(request, ScaleCharToQuantum(*offset++), unknown3);
            unknown3 += GetPixelChannels(request);
          }
          if (nibble < (ssize_t)request->columns)
            break;
          if (SyncAuthenticPixels(request, exception) == MagickFalse)
            break;
          if (request->previous == (Image *)NULL) {
            status = SetImageProgress(request, LoadImageTag,
                                      (MagickOffsetType)y, request->rows);
            if (status == MagickFalse)
              break;
          }
        }
        request->colormap =
            (PixelInfo *)RelinquishMagickMemory(request->colormap);
        request->storage_class = DirectClass;
        request->colors = 0;
      }
    } else {
      offset = pixels;
      y = 0;
      while ((ssize_t)request->rows > y) {
        unknown3 =
            QueueAuthenticPixels(request, 0, y, request->columns, 1, exception);
        if (unknown3 == (Quantum *)NULL)
          break;
        for (nibble = 0; (ssize_t)request->columns > nibble; nibble++) {
          SetPixelRed(request, ScaleCharToQuantum(*offset++), unknown3);
          SetPixelGreen(request, ScaleCharToQuantum(*offset++), unknown3);
          SetPixelBlue(request, ScaleCharToQuantum(*offset++), unknown3);
          if (request->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(request, ScaleCharToQuantum(*offset++), unknown3);
          unknown3 += GetPixelChannels(request);
        }
        if (SyncAuthenticPixels(request, exception) == MagickFalse)
          break;
        if (request->previous == (Image *)NULL) {
          status = SetImageProgress(request, LoadImageTag, (MagickOffsetType)y,
                                    request->rows);
          if (status == MagickFalse)
            break;
        }
        y++;
      }
    }
    if (0 != string)
      colormap = (unsigned char *)RelinquishMagickMemory(colormap);
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if (MagickFalse != EOFBlob(request)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         request->filename);
      break;
    }
    if (0 != image_info->number_scenes)
      if (request->scene >= (image_info->scene + image_info->number_scenes - 1))
        break;
    (void)ReadBlobByte(request);
    magic = ReadBlob(request, 2, (unsigned char *)magick);
    if ((magic != 0) && (0 == memcmp(magick, "\122\314", 2))) {
      AcquireNextImage(image_info, request, exception);
      if ((Image *)NULL == GetNextImageInList(request)) {
        request = DestroyImageList(request);
        return ((Image *)NULL);
      }
      request = SyncNextImageInList(request);
      status = SetImageProgress(request, LoadImagesTag, TellBlob(request),
                                GetBlobSize(request));
      if (MagickFalse == status)
        break;
    }
  } while ((0 != magic) && (0 == memcmp(magick, "\122\314", 2)));
  (void)CloseBlob(request);
  return (GetFirstImageInList(request));
}