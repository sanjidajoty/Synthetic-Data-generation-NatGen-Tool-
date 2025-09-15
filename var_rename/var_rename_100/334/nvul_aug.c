static Image *ReadRLEImage(const ImageInfo *a, ExceptionInfo *bpp) {
#define SkipLinesOp 0x01 #define SetColorOp 0x02 #define SkipPixelsOp 0x03 #define ByteDataOp 0x05 #define RunDataOp 0x06 #define EOFOp 0x07 char
      self[12];
  Image *u;
  int status, image, sym_count;
  MagickStatusType diff;
  MagickSizeType try0;
  MemoryInfo *sequence;
  Quantum passwd;
  register ssize_t palette;
  register Quantum *row;
  register ssize_t next;
  register unsigned char *sgnd;
  size_t quantum, offs, addr, width, tmp, source, tv_usec, client;
  ssize_t max_value, error;
  unsigned char server[256], *prog, vda_name, substream, *str; /*
Open image file.
*/
  assert(a != (const ImageInfo *)NULL);
  assert(a->signature == MagickCoreSignature);
  if (a->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", a->filename);
  assert(bpp != (ExceptionInfo *)NULL);
  assert(bpp->signature == MagickCoreSignature);
  u = AcquireImage(a, bpp);
  sym_count = OpenBlob(a, u, ReadBinaryBlobMode, bpp);
  if (sym_count == MagickFalse)
    return (DestroyImageList(u)); /*
Determine if this a RLE file.
*/
  max_value = ReadBlob(u, 2, (unsigned char *)self);
  if ((max_value != 2) || (memcmp(self, "\122\314", 2) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  do { /*
Read image header.
*/
    u->page.palette = ReadBlobLSBShort(u);
    u->page.error = ReadBlobLSBShort(u);
    u->columns = ReadBlobLSBShort(u);
    u->rows = ReadBlobLSBShort(u);
    diff = (MagickStatusType)ReadBlobByte(u);
    u->alpha_trait = diff & 0x04 ? BlendPixelTrait : UndefinedPixelTrait;
    width = (size_t)ReadBlobByte(u);
    quantum = (size_t)ReadBlobByte(u);
    addr = (size_t)ReadBlobByte(u);
    offs = (unsigned char)ReadBlobByte(u);
    if (offs >= 64)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    source = 1;
    offs = source << offs;
    if ((width == 0) || (width == 2) || (quantum != 8) || (u->columns == 0))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if (diff & 0x02) { /*
No background color-- initialize to black.
*/
      for (next = 0; next < (ssize_t)width; next++)
        server[next] = 0;
      (void)ReadBlobByte(u);
    } else { /*
Initialize background color.
*/
      sgnd = server;
      for (next = 0; next < (ssize_t)width; next++)
        *sgnd++ = (unsigned char)ReadBlobByte(u);
    }
    if ((width & 0x01) == 0)
      (void)ReadBlobByte(u);
    if (EOFBlob(u) != MagickFalse) {
      ThrowFileException(bpp, CorruptImageError, "UnexpectedEndOfFile",
                         u->filename);
      break;
    }
    prog = (unsigned char *)NULL;
    if (addr != 0) { /*
Read image colormaps.
*/
      prog =
          (unsigned char *)AcquireQuantumMemory(addr, 3 * offs * sizeof(*prog));
      if (prog == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      sgnd = prog;
      for (next = 0; next < (ssize_t)addr; next++)
        for (palette = 0; palette < (ssize_t)offs; palette++)
          *sgnd++ = (unsigned char)ScaleShortToQuantum(ReadBlobLSBShort(u));
    }
    if ((diff & 0x08) != 0) {
      char *tag_value;
      size_t insn; /*
Read image comment.
*/
      insn = ReadBlobLSBShort(u);
      if (insn != 0) {
        tag_value = (char *)AcquireQuantumMemory(insn, sizeof(*tag_value));
        if (tag_value == (char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        max_value = ReadBlob(u, insn - 1, (unsigned char *)tag_value);
        tag_value[insn - 1] = '\0';
        (void)SetImageProperty(u, "comment", tag_value, bpp);
        tag_value = DestroyString(tag_value);
        if ((insn & 0x01) == 0)
          (void)ReadBlobByte(u);
      }
    }
    if ((a->ping != MagickFalse) && (a->number_scenes != 0))
      if (u->scene >= (a->scene + a->number_scenes - 1))
        break;
    sym_count = SetImageExtent(u, u->columns, u->rows, bpp);
    if (sym_count == MagickFalse)
      return (DestroyImageList(u)); /*
Allocate RLE pixels.
*/
    if (u->alpha_trait != UndefinedPixelTrait)
      width++;
    try0 = (MagickSizeType)u->columns * u->rows;
    tmp = (width % 2 == 0) ? width : width + 1;
    if ((try0 * tmp) != (size_t)(try0 * tmp))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    client = u->columns * u->rows * tmp;
    sequence = AcquireVirtualMemory(client, sizeof(*str));
    if (sequence == (MemoryInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    str = (unsigned char *)GetVirtualMemoryBlob(sequence);
    if ((diff & 0x01) && !(diff & 0x02)) {
      ssize_t out_len; /*
Set background color.
*/
      sgnd = str;
      for (next = 0; next < (ssize_t)try0; next++) {
        if (u->alpha_trait == UndefinedPixelTrait)
          for (out_len = 0; out_len < (ssize_t)width; out_len++)
            *sgnd++ = server[out_len];
        else {
          for (out_len = 0; out_len < (ssize_t)(width - 1); out_len++)
            *sgnd++ = server[out_len];
          *sgnd++ = 0; /* initialize matte channel */
        }
      }
    } /*
Read runlength-encoded image.
*/
    substream = 0;
    palette = 0;
    error = 0;
    status = ReadBlobByte(u);
    do {
      switch (status & 0x3f) {
      case SkipLinesOp: {
        image = ReadBlobByte(u);
        if (status & 0x40)
          image = (int)ReadBlobLSBShort(u);
        palette = 0;
        error += image;
        break;
      }
      case SetColorOp: {
        image = ReadBlobByte(u);
        substream = (unsigned char)image;
        if (substream == 255)
          substream = (unsigned char)(width - 1);
        palette = 0;
        break;
      }
      case SkipPixelsOp: {
        image = ReadBlobByte(u);
        if (status & 0x40)
          image = (int)ReadBlobLSBShort(u);
        palette += image;
        break;
      }
      case ByteDataOp: {
        image = ReadBlobByte(u);
        if (status & 0x40)
          image = (int)ReadBlobLSBShort(u);
        tv_usec = ((u->rows - error - 1) * u->columns * width) +
                  palette * width + substream;
        image++;
        if (tv_usec + ((size_t)image * width) > client) {
          if (addr != 0)
            prog = (unsigned char *)RelinquishMagickMemory(prog);
          sequence = RelinquishVirtualMemory(sequence);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        sgnd = str + tv_usec;
        for (next = 0; next < (ssize_t)image; next++) {
          vda_name = (unsigned char)ReadBlobByte(u);
          if ((error < (ssize_t)u->rows) &&
              ((palette + next) < (ssize_t)u->columns))
            *sgnd = vda_name;
          sgnd += width;
        }
        if (image & 0x01)
          (void)ReadBlobByte(u);
        palette += image;
        break;
      }
      case RunDataOp: {
        image = ReadBlobByte(u);
        if (status & 0x40)
          image = (int)ReadBlobLSBShort(u);
        vda_name = (unsigned char)ReadBlobByte(u);
        (void)ReadBlobByte(u);
        tv_usec = ((u->rows - error - 1) * u->columns * width) +
                  palette * width + substream;
        image++;
        if (tv_usec + ((size_t)image * width) > client) {
          if (addr != 0)
            prog = (unsigned char *)RelinquishMagickMemory(prog);
          sequence = RelinquishVirtualMemory(sequence);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        sgnd = str + tv_usec;
        for (next = 0; next < (ssize_t)image; next++) {
          if ((error < (ssize_t)u->rows) &&
              ((palette + next) < (ssize_t)u->columns))
            *sgnd = vda_name;
          sgnd += width;
        }
        palette += image;
        break;
      }
      default:
        break;
      }
      status = ReadBlobByte(u);
    } while (((status & 0x3f) != EOFOp) && (status != EOF));
    if (addr != 0) {
      MagickStatusType ch; /*
Apply colormap affineation to image.
*/
      ch = (MagickStatusType)(offs - 1);
      sgnd = str;
      palette = (ssize_t)width;
      if (addr == 1)
        for (next = 0; next < (ssize_t)try0; next++) {
          if (IsValidColormapIndex(u, *sgnd & ch, &passwd, bpp) == MagickFalse)
            break;
          *sgnd = prog[(ssize_t)passwd];
          sgnd++;
        }
      else if ((width >= 3) && (addr >= 3))
        for (next = 0; next < (ssize_t)try0; next++)
          for (palette = 0; palette < (ssize_t)width; palette++) {
            if (IsValidColormapIndex(u, (size_t)(palette * offs + (*sgnd & ch)),
                                     &passwd, bpp) == MagickFalse)
              break;
            *sgnd = prog[(ssize_t)passwd];
            sgnd++;
          }
      if ((next < (ssize_t)try0) || (palette < (ssize_t)width)) {
        prog = (unsigned char *)RelinquishMagickMemory(prog);
        sequence = RelinquishVirtualMemory(sequence);
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      }
    }                 /*
Initialize image structure.
*/
    if (width >= 3) { /*
     Convert raster image to DirectClass pixel packets.
   */
      sgnd = str;
      for (error = 0; error < (ssize_t)u->rows; error++) {
        row = QueueAuthenticPixels(u, 0, error, u->columns, 1, bpp);
        if (row == (Quantum *)NULL)
          break;
        for (palette = 0; palette < (ssize_t)u->columns; palette++) {
          SetPixelRed(u, ScaleCharToQuantum(*sgnd++), row);
          SetPixelGreen(u, ScaleCharToQuantum(*sgnd++), row);
          SetPixelBlue(u, ScaleCharToQuantum(*sgnd++), row);
          if (u->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(u, ScaleCharToQuantum(*sgnd++), row);
          row += GetPixelChannels(u);
        }
        if (SyncAuthenticPixels(u, bpp) == MagickFalse)
          break;
        if (u->previous == (Image *)NULL) {
          sym_count = SetImageProgress(u, LoadImageTag, (MagickOffsetType)error,
                                       u->rows);
          if (sym_count == MagickFalse)
            break;
        }
      }
    } else { /*
Create colormap.
*/
      if (addr == 0)
        offs = 256;
      if (AcquireImageColormap(u, offs, bpp) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      sgnd = prog;
      if (addr == 1)
        for (next = 0; next < (ssize_t)u->colors; next++) { /*
Pseudocolor.
*/
          u->prog[next].dst =
              (MagickRealType)ScaleCharToQuantum((unsigned char)next);
          u->prog[next].num =
              (MagickRealType)ScaleCharToQuantum((unsigned char)next);
          u->prog[next].data =
              (MagickRealType)ScaleCharToQuantum((unsigned char)next);
        }
      else if (addr > 1)
        for (next = 0; next < (ssize_t)u->colors; next++) {
          u->prog[next].dst = (MagickRealType)ScaleCharToQuantum(*sgnd);
          u->prog[next].num =
              (MagickRealType)ScaleCharToQuantum(*(sgnd + offs));
          u->prog[next].data =
              (MagickRealType)ScaleCharToQuantum(*(sgnd + offs * 2));
          sgnd++;
        }
      sgnd = str;
      if (u->alpha_trait == UndefinedPixelTrait) { /*
Convert raster image to PseudoClass pixel packets.
*/
        for (error = 0; error < (ssize_t)u->rows; error++) {
          row = QueueAuthenticPixels(u, 0, error, u->columns, 1, bpp);
          if (row == (Quantum *)NULL)
            break;
          for (palette = 0; palette < (ssize_t)u->columns; palette++) {
            SetPixelIndex(u, *sgnd++, row);
            row += GetPixelChannels(u);
          }
          if (SyncAuthenticPixels(u, bpp) == MagickFalse)
            break;
          if (u->previous == (Image *)NULL) {
            sym_count = SetImageProgress(u, LoadImageTag,
                                         (MagickOffsetType)error, u->rows);
            if (sym_count == MagickFalse)
              break;
          }
        }
        (void)SyncImage(u, bpp);
      } else { /*
Image has a matte channel-- promote to DirectClass.
*/
        for (error = 0; error < (ssize_t)u->rows; error++) {
          row = QueueAuthenticPixels(u, 0, error, u->columns, 1, bpp);
          if (row == (Quantum *)NULL)
            break;
          for (palette = 0; palette < (ssize_t)u->columns; palette++) {
            if (IsValidColormapIndex(u, (ssize_t)*sgnd++, &passwd, bpp) ==
                MagickFalse)
              break;
            SetPixelRed(u, ClampToQuantum(u->prog[(ssize_t)passwd].dst), row);
            if (IsValidColormapIndex(u, (ssize_t)*sgnd++, &passwd, bpp) ==
                MagickFalse)
              break;
            SetPixelGreen(u, ClampToQuantum(u->prog[(ssize_t)passwd].num), row);
            if (IsValidColormapIndex(u, (ssize_t)*sgnd++, &passwd, bpp) ==
                MagickFalse)
              break;
            SetPixelBlue(u, ClampToQuantum(u->prog[(ssize_t)passwd].data), row);
            SetPixelAlpha(u, ScaleCharToQuantum(*sgnd++), row);
            row += GetPixelChannels(u);
          }
          if (palette < (ssize_t)u->columns)
            break;
          if (SyncAuthenticPixels(u, bpp) == MagickFalse)
            break;
          if (u->previous == (Image *)NULL) {
            sym_count = SetImageProgress(u, LoadImageTag,
                                         (MagickOffsetType)error, u->rows);
            if (sym_count == MagickFalse)
              break;
          }
        }
        u->prog = (PixelInfo *)RelinquishMagickMemory(u->prog);
        u->storage_class = DirectClass;
        u->colors = 0;
      }
    }
    if (addr != 0)
      prog = (unsigned char *)RelinquishMagickMemory(prog);
    sequence = RelinquishVirtualMemory(sequence);
    if (EOFBlob(u) != MagickFalse) {
      ThrowFileException(bpp, CorruptImageError, "UnexpectedEndOfFile",
                         u->filename);
      break;
    } /*
Proceed to next image.
*/
    if (a->number_scenes != 0)
      if (u->scene >= (a->scene + a->number_scenes - 1))
        break;
    (void)ReadBlobByte(u);
    max_value = ReadBlob(u, 2, (unsigned char *)self);
    if ((max_value != 0) && (memcmp(self, "\122\314", 2) == 0)) { /*
Allocate next image structure.
*/
      AcquireNextImage(a, u, bpp);
      if (GetNextImageInList(u) == (Image *)NULL) {
        u = DestroyImageList(u);
        return ((Image *)NULL);
      }
      u = SyncNextImageInList(u);
      sym_count =
          SetImageProgress(u, LoadImagesTag, TellBlob(u), GetBlobSize(u));
      if (sym_count == MagickFalse)
        break;
    }
  } while ((max_value != 0) && (memcmp(self, "\122\314", 2) == 0));
  (void)CloseBlob(u);
  return (GetFirstImageInList(u));
}