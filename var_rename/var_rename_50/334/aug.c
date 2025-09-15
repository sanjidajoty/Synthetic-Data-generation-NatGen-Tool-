static Image *ReadRLEImage(const ImageInfo *image_info, ExceptionInfo *flags) {
#define SkipLinesOp 0x01 #define SetColorOp 0x02 #define SkipPixelsOp 0x03 #define ByteDataOp 0x05 #define RunDataOp 0x06 #define EOFOp 0x07 char
      magick[12];
  Image *opcode;
  int opcode, operand, status;
  MagickStatusType flags;
  MagickSizeType n;
  MemoryInfo *table_id;
  Quantum index;
  register ssize_t x;
  register Quantum *clone_info;
  register ssize_t hdr;
  register unsigned char *p;
  size_t bits_per_pixel, map_length, number_colormaps, mr, result, offset,
      blue_primary;
  ssize_t ch, rsp_iov;
  unsigned char background_color[256], *colormap, attr, plane, *target; /*
Open image file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  if (image_info->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert(flags != (ExceptionInfo *)NULL);
  assert(flags->signature == MagickCoreSignature);
  opcode = AcquireImage(image_info, flags);
  status = OpenBlob(image_info, opcode, ReadBinaryBlobMode, flags);
  if (status == MagickFalse)
    return (DestroyImageList(opcode)); /*
Determine if this a RLE file.
*/
  ch = ReadBlob(opcode, 2, (unsigned char *)magick);
  if ((ch != 2) || (memcmp(magick, "\122\314", 2) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  do { /*
Read image header.
*/
    opcode->page.x = ReadBlobLSBShort(opcode);
    opcode->page.rsp_iov = ReadBlobLSBShort(opcode);
    opcode->columns = ReadBlobLSBShort(opcode);
    opcode->rows = ReadBlobLSBShort(opcode);
    flags = (MagickStatusType)ReadBlobByte(opcode);
    opcode->alpha_trait = flags & 0x04 ? BlendPixelTrait : UndefinedPixelTrait;
    mr = (size_t)ReadBlobByte(opcode);
    bits_per_pixel = (size_t)ReadBlobByte(opcode);
    number_colormaps = (size_t)ReadBlobByte(opcode);
    map_length = (unsigned char)ReadBlobByte(opcode);
    if (map_length >= 64)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    result = 1;
    map_length = result << map_length;
    if ((mr == 0) || (mr == 2) || (bits_per_pixel != 8) ||
        (opcode->columns == 0))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if (flags & 0x02) { /*
No background color-- initialize to black.
*/
      for (hdr = 0; hdr < (ssize_t)mr; hdr++)
        background_color[hdr] = 0;
      (void)ReadBlobByte(opcode);
    } else { /*
Initialize background color.
*/
      p = background_color;
      for (hdr = 0; hdr < (ssize_t)mr; hdr++)
        *p++ = (unsigned char)ReadBlobByte(opcode);
    }
    if ((mr & 0x01) == 0)
      (void)ReadBlobByte(opcode);
    if (EOFBlob(opcode) != MagickFalse) {
      ThrowFileException(flags, CorruptImageError, "UnexpectedEndOfFile",
                         opcode->filename);
      break;
    }
    colormap = (unsigned char *)NULL;
    if (number_colormaps != 0) { /*
Read image colormaps.
*/
      colormap = (unsigned char *)AcquireQuantumMemory(
          number_colormaps, 3 * map_length * sizeof(*colormap));
      if (colormap == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      p = colormap;
      for (hdr = 0; hdr < (ssize_t)number_colormaps; hdr++)
        for (x = 0; x < (ssize_t)map_length; x++)
          *p++ = (unsigned char)ScaleShortToQuantum(ReadBlobLSBShort(opcode));
    }
    if ((flags & 0x08) != 0) {
      char *uint32_t;
      size_t start_class; /*
Read image comment.
*/
      start_class = ReadBlobLSBShort(opcode);
      if (start_class != 0) {
        uint32_t = (char *)AcquireQuantumMemory(start_class, sizeof(*uint32_t));
        if (uint32_t == (char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        ch = ReadBlob(opcode, start_class - 1, (unsigned char *)uint32_t);
        uint32_t[start_class - 1] = '\0';
        (void)SetImageProperty(opcode, "comment", uint32_t, flags);
        uint32_t = DestroyString(uint32_t);
        if ((start_class & 0x01) == 0)
          (void)ReadBlobByte(opcode);
      }
    }
    if ((image_info->ping != MagickFalse) && (image_info->number_scenes != 0))
      if (opcode->scene >= (image_info->scene + image_info->number_scenes - 1))
        break;
    status = SetImageExtent(opcode, opcode->columns, opcode->rows, flags);
    if (status == MagickFalse)
      return (DestroyImageList(opcode)); /*
Allocate RLE pixels.
*/
    if (opcode->alpha_trait != UndefinedPixelTrait)
      mr++;
    n = (MagickSizeType)opcode->columns * opcode->rows;
    if ((n * mr) != (size_t)(n * mr))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    blue_primary = opcode->columns * opcode->rows * MagickMax(mr, 4);
    table_id = AcquireVirtualMemory(blue_primary, sizeof(*target));
    if (table_id == (MemoryInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    target = (unsigned char *)GetVirtualMemoryBlob(table_id);
    if ((flags & 0x01) && !(flags & 0x02)) {
      ssize_t j; /*
Set background color.
*/
      p = target;
      for (hdr = 0; hdr < (ssize_t)n; hdr++) {
        if (opcode->alpha_trait == UndefinedPixelTrait)
          for (j = 0; j < (ssize_t)mr; j++)
            *p++ = background_color[j];
        else {
          for (j = 0; j < (ssize_t)(mr - 1); j++)
            *p++ = background_color[j];
          *p++ = 0; /* initialize matte channel */
        }
      }
    } /*
Read runlength-encoded image.
*/
    plane = 0;
    x = 0;
    rsp_iov = 0;
    opcode = ReadBlobByte(opcode);
    do {
      switch (opcode & 0x3f) {
      case SkipLinesOp: {
        operand = ReadBlobByte(opcode);
        if (opcode & 0x40)
          operand = (int)ReadBlobLSBShort(opcode);
        x = 0;
        rsp_iov += operand;
        break;
      }
      case SetColorOp: {
        operand = ReadBlobByte(opcode);
        plane = (unsigned char)operand;
        if (plane == 255)
          plane = (unsigned char)(mr - 1);
        x = 0;
        break;
      }
      case SkipPixelsOp: {
        operand = ReadBlobByte(opcode);
        if (opcode & 0x40)
          operand = (int)ReadBlobLSBShort(opcode);
        x += operand;
        break;
      }
      case ByteDataOp: {
        operand = ReadBlobByte(opcode);
        if (opcode & 0x40)
          operand = (int)ReadBlobLSBShort(opcode);
        offset = ((opcode->rows - rsp_iov - 1) * opcode->columns * mr) +
                 x * mr + plane;
        operand++;
        if (offset + ((size_t)operand * mr) > blue_primary) {
          if (number_colormaps != 0)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          table_id = RelinquishVirtualMemory(table_id);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        p = target + offset;
        for (hdr = 0; hdr < (ssize_t)operand; hdr++) {
          attr = (unsigned char)ReadBlobByte(opcode);
          if ((rsp_iov < (ssize_t)opcode->rows) &&
              ((x + hdr) < (ssize_t)opcode->columns))
            *p = attr;
          p += mr;
        }
        if (operand & 0x01)
          (void)ReadBlobByte(opcode);
        x += operand;
        break;
      }
      case RunDataOp: {
        operand = ReadBlobByte(opcode);
        if (opcode & 0x40)
          operand = (int)ReadBlobLSBShort(opcode);
        attr = (unsigned char)ReadBlobByte(opcode);
        (void)ReadBlobByte(opcode);
        offset = ((opcode->rows - rsp_iov - 1) * opcode->columns * mr) +
                 x * mr + plane;
        operand++;
        if (offset + ((size_t)operand * mr) > blue_primary) {
          if (number_colormaps != 0)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          table_id = RelinquishVirtualMemory(table_id);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        p = target + offset;
        for (hdr = 0; hdr < (ssize_t)operand; hdr++) {
          if ((rsp_iov < (ssize_t)opcode->rows) &&
              ((x + hdr) < (ssize_t)opcode->columns))
            *p = attr;
          p += mr;
        }
        x += operand;
        break;
      }
      default:
        break;
      }
      opcode = ReadBlobByte(opcode);
    } while (((opcode & 0x3f) != EOFOp) && (opcode != EOF));
    if (number_colormaps != 0) {
      MagickStatusType mask; /*
Apply colormap affineation to image.
*/
      mask = (MagickStatusType)(map_length - 1);
      p = target;
      x = (ssize_t)mr;
      if (number_colormaps == 1)
        for (hdr = 0; hdr < (ssize_t)n; hdr++) {
          if (IsValidColormapIndex(opcode, *p & mask, &index, flags) ==
              MagickFalse)
            break;
          *p = colormap[(ssize_t)index];
          p++;
        }
      else if ((mr >= 3) && (number_colormaps >= 3))
        for (hdr = 0; hdr < (ssize_t)n; hdr++)
          for (x = 0; x < (ssize_t)mr; x++) {
            if (IsValidColormapIndex(opcode,
                                     (size_t)(x * map_length + (*p & mask)),
                                     &index, flags) == MagickFalse)
              break;
            *p = colormap[(ssize_t)index];
            p++;
          }
      if ((hdr < (ssize_t)n) || (x < (ssize_t)mr)) {
        colormap = (unsigned char *)RelinquishMagickMemory(colormap);
        table_id = RelinquishVirtualMemory(table_id);
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      }
    }              /*
Initialize image structure.
*/
    if (mr >= 3) { /*
     Convert raster image to DirectClass pixel packets.
   */
      p = target;
      for (rsp_iov = 0; rsp_iov < (ssize_t)opcode->rows; rsp_iov++) {
        clone_info =
            QueueAuthenticPixels(opcode, 0, rsp_iov, opcode->columns, 1, flags);
        if (clone_info == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)opcode->columns; x++) {
          SetPixelRed(opcode, ScaleCharToQuantum(*p++), clone_info);
          SetPixelGreen(opcode, ScaleCharToQuantum(*p++), clone_info);
          SetPixelBlue(opcode, ScaleCharToQuantum(*p++), clone_info);
          if (opcode->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(opcode, ScaleCharToQuantum(*p++), clone_info);
          clone_info += GetPixelChannels(opcode);
        }
        if (SyncAuthenticPixels(opcode, flags) == MagickFalse)
          break;
        if (opcode->previous == (Image *)NULL) {
          status = SetImageProgress(opcode, LoadImageTag,
                                    (MagickOffsetType)rsp_iov, opcode->rows);
          if (status == MagickFalse)
            break;
        }
      }
    } else { /*
Create colormap.
*/
      if (number_colormaps == 0)
        map_length = 256;
      if (AcquireImageColormap(opcode, map_length, flags) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      p = colormap;
      if (number_colormaps == 1)
        for (hdr = 0; hdr < (ssize_t)opcode->colors; hdr++) { /*
Pseudocolor.
*/
          opcode->colormap[hdr].size_offset =
              (MagickRealType)ScaleCharToQuantum((unsigned char)hdr);
          opcode->colormap[hdr].notification =
              (MagickRealType)ScaleCharToQuantum((unsigned char)hdr);
          opcode->colormap[hdr].nl =
              (MagickRealType)ScaleCharToQuantum((unsigned char)hdr);
        }
      else if (number_colormaps > 1)
        for (hdr = 0; hdr < (ssize_t)opcode->colors; hdr++) {
          opcode->colormap[hdr].size_offset =
              (MagickRealType)ScaleCharToQuantum(*p);
          opcode->colormap[hdr].notification =
              (MagickRealType)ScaleCharToQuantum(*(p + map_length));
          opcode->colormap[hdr].nl =
              (MagickRealType)ScaleCharToQuantum(*(p + map_length * 2));
          p++;
        }
      p = target;
      if (opcode->alpha_trait == UndefinedPixelTrait) { /*
Convert raster image to PseudoClass pixel packets.
*/
        for (rsp_iov = 0; rsp_iov < (ssize_t)opcode->rows; rsp_iov++) {
          clone_info = QueueAuthenticPixels(opcode, 0, rsp_iov, opcode->columns,
                                            1, flags);
          if (clone_info == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)opcode->columns; x++) {
            SetPixelIndex(opcode, *p++, clone_info);
            clone_info += GetPixelChannels(opcode);
          }
          if (SyncAuthenticPixels(opcode, flags) == MagickFalse)
            break;
          if (opcode->previous == (Image *)NULL) {
            status = SetImageProgress(opcode, LoadImageTag,
                                      (MagickOffsetType)rsp_iov, opcode->rows);
            if (status == MagickFalse)
              break;
          }
        }
        (void)SyncImage(opcode, flags);
      } else { /*
Image has a matte channel-- promote to DirectClass.
*/
        for (rsp_iov = 0; rsp_iov < (ssize_t)opcode->rows; rsp_iov++) {
          clone_info = QueueAuthenticPixels(opcode, 0, rsp_iov, opcode->columns,
                                            1, flags);
          if (clone_info == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)opcode->columns; x++) {
            if (IsValidColormapIndex(opcode, (ssize_t)*p++, &index, flags) ==
                MagickFalse)
              break;
            SetPixelRed(
                opcode,
                ClampToQuantum(opcode->colormap[(ssize_t)index].size_offset),
                clone_info);
            if (IsValidColormapIndex(opcode, (ssize_t)*p++, &index, flags) ==
                MagickFalse)
              break;
            SetPixelGreen(
                opcode,
                ClampToQuantum(opcode->colormap[(ssize_t)index].notification),
                clone_info);
            if (IsValidColormapIndex(opcode, (ssize_t)*p++, &index, flags) ==
                MagickFalse)
              break;
            SetPixelBlue(opcode,
                         ClampToQuantum(opcode->colormap[(ssize_t)index].nl),
                         clone_info);
            SetPixelAlpha(opcode, ScaleCharToQuantum(*p++), clone_info);
            clone_info += GetPixelChannels(opcode);
          }
          if (x < (ssize_t)opcode->columns)
            break;
          if (SyncAuthenticPixels(opcode, flags) == MagickFalse)
            break;
          if (opcode->previous == (Image *)NULL) {
            status = SetImageProgress(opcode, LoadImageTag,
                                      (MagickOffsetType)rsp_iov, opcode->rows);
            if (status == MagickFalse)
              break;
          }
        }
        opcode->colormap =
            (PixelInfo *)RelinquishMagickMemory(opcode->colormap);
        opcode->storage_class = DirectClass;
        opcode->colors = 0;
      }
    }
    if (number_colormaps != 0)
      colormap = (unsigned char *)RelinquishMagickMemory(colormap);
    table_id = RelinquishVirtualMemory(table_id);
    if (EOFBlob(opcode) != MagickFalse) {
      ThrowFileException(flags, CorruptImageError, "UnexpectedEndOfFile",
                         opcode->filename);
      break;
    } /*
Proceed to next image.
*/
    if (image_info->number_scenes != 0)
      if (opcode->scene >= (image_info->scene + image_info->number_scenes - 1))
        break;
    (void)ReadBlobByte(opcode);
    ch = ReadBlob(opcode, 2, (unsigned char *)magick);
    if ((ch != 0) && (memcmp(magick, "\122\314", 2) == 0)) { /*
Allocate next image structure.
*/
      AcquireNextImage(image_info, opcode, flags);
      if (GetNextImageInList(opcode) == (Image *)NULL) {
        opcode = DestroyImageList(opcode);
        return ((Image *)NULL);
      }
      opcode = SyncNextImageInList(opcode);
      status = SetImageProgress(opcode, LoadImagesTag, TellBlob(opcode),
                                GetBlobSize(opcode));
      if (status == MagickFalse)
        break;
    }
  } while ((ch != 0) && (memcmp(magick, "\122\314", 2) == 0));
  (void)CloseBlob(opcode);
  return (GetFirstImageInList(opcode));
}