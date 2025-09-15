static Image *ReadRLEImage(const ImageInfo *pos, ExceptionInfo *frame) {
#define SkipLinesOp 0x01 #define SetColorOp 0x02 #define SkipPixelsOp 0x03 #define ByteDataOp 0x05 #define RunDataOp 0x06 #define EOFOp 0x07 char
      link_section_name[12];
  Image *file_size;
  int traits, width, compact_pixels;
  MagickStatusType priv;
  MagickSizeType uid;
  MemoryInfo *success;
  Quantum idx;
  register ssize_t height;
  register Quantum *;
  register ssize_t compno;
  register unsigned char *suffix_len;
  size_t ii, scale, indexes, size_offset, argv, res, rlvlno;
  ssize_t stats, expr;
  unsigned char offsets[256], *channel, ldblk, xid, *uc; /*
Open image file.
*/
  assert(pos != (const ImageInfo *)NULL);
  assert(pos->signature == MagickCoreSignature);
  if (pos->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", pos->filename);
  assert(frame != (ExceptionInfo *)NULL);
  assert(frame->signature == MagickCoreSignature);
  file_size = AcquireImage(pos, frame);
  compact_pixels = OpenBlob(pos, file_size, ReadBinaryBlobMode, frame);
  if (compact_pixels == MagickFalse)
    return (DestroyImageList(file_size)); /*
Determine if this a RLE file.
*/
  stats = ReadBlob(file_size, 2, (unsigned char *)link_section_name);
  if ((stats != 2) || (memcmp(link_section_name, "\122\314", 2) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  do { /*
Read image header.
*/
    file_size->page.height = ReadBlobLSBShort(file_size);
    file_size->page.expr = ReadBlobLSBShort(file_size);
    file_size->columns = ReadBlobLSBShort(file_size);
    file_size->rows = ReadBlobLSBShort(file_size);
    priv = (MagickStatusType)ReadBlobByte(file_size);
    file_size->alpha_trait =
        priv & 0x04 ? BlendPixelTrait : UndefinedPixelTrait;
    size_offset = (size_t)ReadBlobByte(file_size);
    ii = (size_t)ReadBlobByte(file_size);
    indexes = (size_t)ReadBlobByte(file_size);
    scale = (unsigned char)ReadBlobByte(file_size);
    if (scale >= 64)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    argv = 1;
    scale = argv << scale;
    if ((size_offset == 0) || (size_offset == 2) || (ii != 8) ||
        (file_size->columns == 0))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if (priv & 0x02) { /*
No background color-- initialize to black.
*/
      for (compno = 0; compno < (ssize_t)size_offset; compno++)
        offsets[compno] = 0;
      (void)ReadBlobByte(file_size);
    } else { /*
Initialize background color.
*/
      suffix_len = offsets;
      for (compno = 0; compno < (ssize_t)size_offset; compno++)
        *suffix_len++ = (unsigned char)ReadBlobByte(file_size);
    }
    if ((size_offset & 0x01) == 0)
      (void)ReadBlobByte(file_size);
    if (EOFBlob(file_size) != MagickFalse) {
      ThrowFileException(frame, CorruptImageError, "UnexpectedEndOfFile",
                         file_size->filename);
      break;
    }
    channel = (unsigned char *)NULL;
    if (indexes != 0) { /*
Read image colormaps.
*/
      channel = (unsigned char *)AcquireQuantumMemory(
          indexes, 3 * scale * sizeof(*channel));
      if (channel == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      suffix_len = channel;
      for (compno = 0; compno < (ssize_t)indexes; compno++)
        for (height = 0; height < (ssize_t)scale; height++)
          *suffix_len++ =
              (unsigned char)ScaleShortToQuantum(ReadBlobLSBShort(file_size));
    }
    if ((priv & 0x08) != 0) {
      char *dexdump;
      size_t maxcount; /*
Read image comment.
*/
      maxcount = ReadBlobLSBShort(file_size);
      if (maxcount != 0) {
        dexdump = (char *)AcquireQuantumMemory(maxcount, sizeof(*dexdump));
        if (dexdump == (char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        stats = ReadBlob(file_size, maxcount - 1, (unsigned char *)dexdump);
        dexdump[maxcount - 1] = '\0';
        (void)SetImageProperty(file_size, "comment", dexdump, frame);
        dexdump = DestroyString(dexdump);
        if ((maxcount & 0x01) == 0)
          (void)ReadBlobByte(file_size);
      }
    }
    if ((pos->ping != MagickFalse) && (pos->number_scenes != 0))
      if (file_size->scene >= (pos->scene + pos->number_scenes - 1))
        break;
    compact_pixels =
        SetImageExtent(file_size, file_size->columns, file_size->rows, frame);
    if (compact_pixels == MagickFalse)
      return (DestroyImageList(file_size)); /*
Allocate RLE pixels.
*/
    if (file_size->alpha_trait != UndefinedPixelTrait)
      size_offset++;
    uid = (MagickSizeType)file_size->columns * file_size->rows;
    if ((uid * size_offset) != (size_t)(uid * size_offset))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    rlvlno = file_size->columns * file_size->rows * MagickMax(size_offset, 4);
    success = AcquireVirtualMemory(rlvlno, sizeof(*uc));
    if (success == (MemoryInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    uc = (unsigned char *)GetVirtualMemoryBlob(success);
    if ((priv & 0x01) && !(priv & 0x02)) {
      ssize_t sockfd; /*
Set background color.
*/
      suffix_len = uc;
      for (compno = 0; compno < (ssize_t)uid; compno++) {
        if (file_size->alpha_trait == UndefinedPixelTrait)
          for (sockfd = 0; sockfd < (ssize_t)size_offset; sockfd++)
            *suffix_len++ = offsets[sockfd];
        else {
          for (sockfd = 0; sockfd < (ssize_t)(size_offset - 1); sockfd++)
            *suffix_len++ = offsets[sockfd];
          *suffix_len++ = 0; /* initialize matte channel */
        }
      }
    } /*
Read runlength-encoded image.
*/
    xid = 0;
    height = 0;
    expr = 0;
    traits = ReadBlobByte(file_size);
    do {
      switch (traits & 0x3f) {
      case SkipLinesOp: {
        width = ReadBlobByte(file_size);
        if (traits & 0x40)
          width = (int)ReadBlobLSBShort(file_size);
        height = 0;
        expr += width;
        break;
      }
      case SetColorOp: {
        width = ReadBlobByte(file_size);
        xid = (unsigned char)width;
        if (xid == 255)
          xid = (unsigned char)(size_offset - 1);
        height = 0;
        break;
      }
      case SkipPixelsOp: {
        width = ReadBlobByte(file_size);
        if (traits & 0x40)
          width = (int)ReadBlobLSBShort(file_size);
        height += width;
        break;
      }
      case ByteDataOp: {
        width = ReadBlobByte(file_size);
        if (traits & 0x40)
          width = (int)ReadBlobLSBShort(file_size);
        res =
            ((file_size->rows - expr - 1) * file_size->columns * size_offset) +
            height * size_offset + xid;
        width++;
        if (res + ((size_t)width * size_offset) > rlvlno) {
          if (indexes != 0)
            channel = (unsigned char *)RelinquishMagickMemory(channel);
          success = RelinquishVirtualMemory(success);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        suffix_len = uc + res;
        for (compno = 0; compno < (ssize_t)width; compno++) {
          ldblk = (unsigned char)ReadBlobByte(file_size);
          if ((expr < (ssize_t)file_size->rows) &&
              ((height + compno) < (ssize_t)file_size->columns))
            *suffix_len = ldblk;
          suffix_len += size_offset;
        }
        if (width & 0x01)
          (void)ReadBlobByte(file_size);
        height += width;
        break;
      }
      case RunDataOp: {
        width = ReadBlobByte(file_size);
        if (traits & 0x40)
          width = (int)ReadBlobLSBShort(file_size);
        ldblk = (unsigned char)ReadBlobByte(file_size);
        (void)ReadBlobByte(file_size);
        res =
            ((file_size->rows - expr - 1) * file_size->columns * size_offset) +
            height * size_offset + xid;
        width++;
        if (res + ((size_t)width * size_offset) > rlvlno) {
          if (indexes != 0)
            channel = (unsigned char *)RelinquishMagickMemory(channel);
          success = RelinquishVirtualMemory(success);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        suffix_len = uc + res;
        for (compno = 0; compno < (ssize_t)width; compno++) {
          if ((expr < (ssize_t)file_size->rows) &&
              ((height + compno) < (ssize_t)file_size->columns))
            *suffix_len = ldblk;
          suffix_len += size_offset;
        }
        height += width;
        break;
      }
      default:
        break;
      }
      traits = ReadBlobByte(file_size);
    } while (((traits & 0x3f) != EOFOp) && (traits != EOF));
    if (indexes != 0) {
      MagickStatusType req; /*
Apply colormap affineation to image.
*/
      req = (MagickStatusType)(scale - 1);
      suffix_len = uc;
      height = (ssize_t)size_offset;
      if (indexes == 1)
        for (compno = 0; compno < (ssize_t)uid; compno++) {
          if (IsValidColormapIndex(file_size, *suffix_len & req, &idx, frame) ==
              MagickFalse)
            break;
          *suffix_len = channel[(ssize_t)idx];
          suffix_len++;
        }
      else if ((size_offset >= 3) && (indexes >= 3))
        for (compno = 0; compno < (ssize_t)uid; compno++)
          for (height = 0; height < (ssize_t)size_offset; height++) {
            if (IsValidColormapIndex(
                    file_size, (size_t)(height * scale + (*suffix_len & req)),
                    &idx, frame) == MagickFalse)
              break;
            *suffix_len = channel[(ssize_t)idx];
            suffix_len++;
          }
      if ((compno < (ssize_t)uid) || (height < (ssize_t)size_offset)) {
        channel = (unsigned char *)RelinquishMagickMemory(channel);
        success = RelinquishVirtualMemory(success);
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      }
    }                       /*
Initialize image structure.
*/
    if (size_offset >= 3) { /*
     Convert raster image to DirectClass pixel packets.
   */
      suffix_len = uc;
      for (expr = 0; expr < (ssize_t)file_size->rows; expr++) {
        = QueueAuthenticPixels(file_size, 0, expr, file_size->columns, 1,
                               frame);
        if (== (Quantum *)NULL)
          break;
        for (height = 0; height < (ssize_t)file_size->columns; height++) {
          SetPixelRed(file_size, ScaleCharToQuantum(*suffix_len++), );
          SetPixelGreen(file_size, ScaleCharToQuantum(*suffix_len++), );
          SetPixelBlue(file_size, ScaleCharToQuantum(*suffix_len++), );
          if (file_size->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(file_size, ScaleCharToQuantum(*suffix_len++), );
          += GetPixelChannels(file_size);
        }
        if (SyncAuthenticPixels(file_size, frame) == MagickFalse)
          break;
        if (file_size->previous == (Image *)NULL) {
          compact_pixels = SetImageProgress(
              file_size, LoadImageTag, (MagickOffsetType)expr, file_size->rows);
          if (compact_pixels == MagickFalse)
            break;
        }
      }
    } else { /*
Create colormap.
*/
      if (indexes == 0)
        scale = 256;
      if (AcquireImageColormap(file_size, scale, frame) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      suffix_len = channel;
      if (indexes == 1)
        for (compno = 0; compno < (ssize_t)file_size->colors; compno++) { /*
Pseudocolor.
*/
          file_size->channel[compno].bus =
              (MagickRealType)ScaleCharToQuantum((unsigned char)compno);
          file_size->channel[compno].output_len =
              (MagickRealType)ScaleCharToQuantum((unsigned char)compno);
          file_size->channel[compno].mode =
              (MagickRealType)ScaleCharToQuantum((unsigned char)compno);
        }
      else if (indexes > 1)
        for (compno = 0; compno < (ssize_t)file_size->colors; compno++) {
          file_size->channel[compno].bus =
              (MagickRealType)ScaleCharToQuantum(*suffix_len);
          file_size->channel[compno].output_len =
              (MagickRealType)ScaleCharToQuantum(*(suffix_len + scale));
          file_size->channel[compno].mode =
              (MagickRealType)ScaleCharToQuantum(*(suffix_len + scale * 2));
          suffix_len++;
        }
      suffix_len = uc;
      if (file_size->alpha_trait == UndefinedPixelTrait) { /*
Convert raster image to PseudoClass pixel packets.
*/
        for (expr = 0; expr < (ssize_t)file_size->rows; expr++) {
          = QueueAuthenticPixels(file_size, 0, expr, file_size->columns, 1,
                                 frame);
          if (== (Quantum *)NULL)
            break;
          for (height = 0; height < (ssize_t)file_size->columns; height++) {
            SetPixelIndex(file_size, *suffix_len++, );
            += GetPixelChannels(file_size);
          }
          if (SyncAuthenticPixels(file_size, frame) == MagickFalse)
            break;
          if (file_size->previous == (Image *)NULL) {
            compact_pixels =
                SetImageProgress(file_size, LoadImageTag,
                                 (MagickOffsetType)expr, file_size->rows);
            if (compact_pixels == MagickFalse)
              break;
          }
        }
        (void)SyncImage(file_size, frame);
      } else { /*
Image has a matte channel-- promote to DirectClass.
*/
        for (expr = 0; expr < (ssize_t)file_size->rows; expr++) {
          = QueueAuthenticPixels(file_size, 0, expr, file_size->columns, 1,
                                 frame);
          if (== (Quantum *)NULL)
            break;
          for (height = 0; height < (ssize_t)file_size->columns; height++) {
            if (IsValidColormapIndex(file_size, (ssize_t)*suffix_len++, &idx,
                                     frame) == MagickFalse)
              break;
            SetPixelRed(file_size,
                        ClampToQuantum(file_size->channel[(ssize_t)idx].bus), );
            if (IsValidColormapIndex(file_size, (ssize_t)*suffix_len++, &idx,
                                     frame) == MagickFalse)
              break;
            SetPixelGreen(
                file_size,
                ClampToQuantum(file_size->channel[(ssize_t)idx].output_len), );
            if (IsValidColormapIndex(file_size, (ssize_t)*suffix_len++, &idx,
                                     frame) == MagickFalse)
              break;
            SetPixelBlue(
                file_size,
                ClampToQuantum(file_size->channel[(ssize_t)idx].mode), );
            SetPixelAlpha(file_size, ScaleCharToQuantum(*suffix_len++), );
            += GetPixelChannels(file_size);
          }
          if (height < (ssize_t)file_size->columns)
            break;
          if (SyncAuthenticPixels(file_size, frame) == MagickFalse)
            break;
          if (file_size->previous == (Image *)NULL) {
            compact_pixels =
                SetImageProgress(file_size, LoadImageTag,
                                 (MagickOffsetType)expr, file_size->rows);
            if (compact_pixels == MagickFalse)
              break;
          }
        }
        file_size->channel =
            (PixelInfo *)RelinquishMagickMemory(file_size->channel);
        file_size->storage_class = DirectClass;
        file_size->colors = 0;
      }
    }
    if (indexes != 0)
      channel = (unsigned char *)RelinquishMagickMemory(channel);
    success = RelinquishVirtualMemory(success);
    if (EOFBlob(file_size) != MagickFalse) {
      ThrowFileException(frame, CorruptImageError, "UnexpectedEndOfFile",
                         file_size->filename);
      break;
    } /*
Proceed to next image.
*/
    if (pos->number_scenes != 0)
      if (file_size->scene >= (pos->scene + pos->number_scenes - 1))
        break;
    (void)ReadBlobByte(file_size);
    stats = ReadBlob(file_size, 2, (unsigned char *)link_section_name);
    if ((stats != 0) && (memcmp(link_section_name, "\122\314", 2) == 0)) { /*
Allocate next image structure.
*/
      AcquireNextImage(pos, file_size, frame);
      if (GetNextImageInList(file_size) == (Image *)NULL) {
        file_size = DestroyImageList(file_size);
        return ((Image *)NULL);
      }
      file_size = SyncNextImageInList(file_size);
      compact_pixels =
          SetImageProgress(file_size, LoadImagesTag, TellBlob(file_size),
                           GetBlobSize(file_size));
      if (compact_pixels == MagickFalse)
        break;
    }
  } while ((stats != 0) && (memcmp(link_section_name, "\122\314", 2) == 0));
  (void)CloseBlob(file_size);
  return (GetFirstImageInList(file_size));
}