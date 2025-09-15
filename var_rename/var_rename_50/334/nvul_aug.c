static Image *ReadRLEImage(const ImageInfo *ldblk, ExceptionInfo *op) {
#define SkipLinesOp 0x01 #define SetColorOp 0x02 #define SkipPixelsOp 0x03 #define ByteDataOp 0x05 #define RunDataOp 0x06 #define EOFOp 0x07 char
      sin_family[12];
  Image *method;
  int opcode, dummy, status;
  MagickStatusType prcvind;
  MagickSizeType message;
  MemoryInfo *pixel_info;
  Quantum index;
  register ssize_t x;
  register Quantum *q;
  register ssize_t output;
  register unsigned char *sections;
  size_t t2, map_length, number_colormaps, m, width, one, rowbytes,
      pixel_info_length;
  ssize_t count, number_pixels;
  unsigned char background_color[256], *colormap, pixel, delta, *mask; /*
Open image file.
*/
  assert(ldblk != (const ImageInfo *)NULL);
  assert(ldblk->signature == MagickCoreSignature);
  if (ldblk->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", ldblk->filename);
  assert(op != (ExceptionInfo *)NULL);
  assert(op->signature == MagickCoreSignature);
  method = AcquireImage(ldblk, op);
  status = OpenBlob(ldblk, method, ReadBinaryBlobMode, op);
  if (status == MagickFalse)
    return (DestroyImageList(method)); /*
Determine if this a RLE file.
*/
  count = ReadBlob(method, 2, (unsigned char *)sin_family);
  if ((count != 2) || (memcmp(sin_family, "\122\314", 2) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  do { /*
Read image header.
*/
    method->page.x = ReadBlobLSBShort(method);
    method->page.number_pixels = ReadBlobLSBShort(method);
    method->columns = ReadBlobLSBShort(method);
    method->rows = ReadBlobLSBShort(method);
    prcvind = (MagickStatusType)ReadBlobByte(method);
    method->alpha_trait =
        prcvind & 0x04 ? BlendPixelTrait : UndefinedPixelTrait;
    m = (size_t)ReadBlobByte(method);
    t2 = (size_t)ReadBlobByte(method);
    number_colormaps = (size_t)ReadBlobByte(method);
    map_length = (unsigned char)ReadBlobByte(method);
    if (map_length >= 64)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    one = 1;
    map_length = one << map_length;
    if ((m == 0) || (m == 2) || (t2 != 8) || (method->columns == 0))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if (prcvind & 0x02) { /*
No background color-- initialize to black.
*/
      for (output = 0; output < (ssize_t)m; output++)
        background_color[output] = 0;
      (void)ReadBlobByte(method);
    } else { /*
Initialize background color.
*/
      sections = background_color;
      for (output = 0; output < (ssize_t)m; output++)
        *sections++ = (unsigned char)ReadBlobByte(method);
    }
    if ((m & 0x01) == 0)
      (void)ReadBlobByte(method);
    if (EOFBlob(method) != MagickFalse) {
      ThrowFileException(op, CorruptImageError, "UnexpectedEndOfFile",
                         method->filename);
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
      sections = colormap;
      for (output = 0; output < (ssize_t)number_colormaps; output++)
        for (x = 0; x < (ssize_t)map_length; x++)
          *sections++ =
              (unsigned char)ScaleShortToQuantum(ReadBlobLSBShort(method));
    }
    if ((prcvind & 0x08) != 0) {
      char *comment;
      size_t length; /*
Read image comment.
*/
      length = ReadBlobLSBShort(method);
      if (length != 0) {
        comment = (char *)AcquireQuantumMemory(length, sizeof(*comment));
        if (comment == (char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        count = ReadBlob(method, length - 1, (unsigned char *)comment);
        comment[length - 1] = '\0';
        (void)SetImageProperty(method, "comment", comment, op);
        comment = DestroyString(comment);
        if ((length & 0x01) == 0)
          (void)ReadBlobByte(method);
      }
    }
    if ((ldblk->ping != MagickFalse) && (ldblk->number_scenes != 0))
      if (method->scene >= (ldblk->scene + ldblk->number_scenes - 1))
        break;
    status = SetImageExtent(method, method->columns, method->rows, op);
    if (status == MagickFalse)
      return (DestroyImageList(method)); /*
Allocate RLE pixels.
*/
    if (method->alpha_trait != UndefinedPixelTrait)
      m++;
    message = (MagickSizeType)method->columns * method->rows;
    width = (m % 2 == 0) ? m : m + 1;
    if ((message * width) != (size_t)(message * width))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixel_info_length = method->columns * method->rows * width;
    pixel_info = AcquireVirtualMemory(pixel_info_length, sizeof(*mask));
    if (pixel_info == (MemoryInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    mask = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    if ((prcvind & 0x01) && !(prcvind & 0x02)) {
      ssize_t scene; /*
Set background color.
*/
      sections = mask;
      for (output = 0; output < (ssize_t)message; output++) {
        if (method->alpha_trait == UndefinedPixelTrait)
          for (scene = 0; scene < (ssize_t)m; scene++)
            *sections++ = background_color[scene];
        else {
          for (scene = 0; scene < (ssize_t)(m - 1); scene++)
            *sections++ = background_color[scene];
          *sections++ = 0; /* initialize matte channel */
        }
      }
    } /*
Read runlength-encoded image.
*/
    delta = 0;
    x = 0;
    number_pixels = 0;
    opcode = ReadBlobByte(method);
    do {
      switch (opcode & 0x3f) {
      case SkipLinesOp: {
        dummy = ReadBlobByte(method);
        if (opcode & 0x40)
          dummy = (int)ReadBlobLSBShort(method);
        x = 0;
        number_pixels += dummy;
        break;
      }
      case SetColorOp: {
        dummy = ReadBlobByte(method);
        delta = (unsigned char)dummy;
        if (delta == 255)
          delta = (unsigned char)(m - 1);
        x = 0;
        break;
      }
      case SkipPixelsOp: {
        dummy = ReadBlobByte(method);
        if (opcode & 0x40)
          dummy = (int)ReadBlobLSBShort(method);
        x += dummy;
        break;
      }
      case ByteDataOp: {
        dummy = ReadBlobByte(method);
        if (opcode & 0x40)
          dummy = (int)ReadBlobLSBShort(method);
        rowbytes = ((method->rows - number_pixels - 1) * method->columns * m) +
                   x * m + delta;
        dummy++;
        if (rowbytes + ((size_t)dummy * m) > pixel_info_length) {
          if (number_colormaps != 0)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        sections = mask + rowbytes;
        for (output = 0; output < (ssize_t)dummy; output++) {
          pixel = (unsigned char)ReadBlobByte(method);
          if ((number_pixels < (ssize_t)method->rows) &&
              ((x + output) < (ssize_t)method->columns))
            *sections = pixel;
          sections += m;
        }
        if (dummy & 0x01)
          (void)ReadBlobByte(method);
        x += dummy;
        break;
      }
      case RunDataOp: {
        dummy = ReadBlobByte(method);
        if (opcode & 0x40)
          dummy = (int)ReadBlobLSBShort(method);
        pixel = (unsigned char)ReadBlobByte(method);
        (void)ReadBlobByte(method);
        rowbytes = ((method->rows - number_pixels - 1) * method->columns * m) +
                   x * m + delta;
        dummy++;
        if (rowbytes + ((size_t)dummy * m) > pixel_info_length) {
          if (number_colormaps != 0)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        sections = mask + rowbytes;
        for (output = 0; output < (ssize_t)dummy; output++) {
          if ((number_pixels < (ssize_t)method->rows) &&
              ((x + output) < (ssize_t)method->columns))
            *sections = pixel;
          sections += m;
        }
        x += dummy;
        break;
      }
      default:
        break;
      }
      opcode = ReadBlobByte(method);
    } while (((opcode & 0x3f) != EOFOp) && (opcode != EOF));
    if (number_colormaps != 0) {
      MagickStatusType mask; /*
Apply colormap affineation to image.
*/
      mask = (MagickStatusType)(map_length - 1);
      sections = mask;
      x = (ssize_t)m;
      if (number_colormaps == 1)
        for (output = 0; output < (ssize_t)message; output++) {
          if (IsValidColormapIndex(method, *sections & mask, &index, op) ==
              MagickFalse)
            break;
          *sections = colormap[(ssize_t)index];
          sections++;
        }
      else if ((m >= 3) && (number_colormaps >= 3))
        for (output = 0; output < (ssize_t)message; output++)
          for (x = 0; x < (ssize_t)m; x++) {
            if (IsValidColormapIndex(
                    method, (size_t)(x * map_length + (*sections & mask)),
                    &index, op) == MagickFalse)
              break;
            *sections = colormap[(ssize_t)index];
            sections++;
          }
      if ((output < (ssize_t)message) || (x < (ssize_t)m)) {
        colormap = (unsigned char *)RelinquishMagickMemory(colormap);
        pixel_info = RelinquishVirtualMemory(pixel_info);
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      }
    }             /*
Initialize image structure.
*/
    if (m >= 3) { /*
     Convert raster image to DirectClass pixel packets.
   */
      sections = mask;
      for (number_pixels = 0; number_pixels < (ssize_t)method->rows;
           number_pixels++) {
        q = QueueAuthenticPixels(method, 0, number_pixels, method->columns, 1,
                                 op);
        if (q == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)method->columns; x++) {
          SetPixelRed(method, ScaleCharToQuantum(*sections++), q);
          SetPixelGreen(method, ScaleCharToQuantum(*sections++), q);
          SetPixelBlue(method, ScaleCharToQuantum(*sections++), q);
          if (method->alpha_trait != UndefinedPixelTrait)
            SetPixelAlpha(method, ScaleCharToQuantum(*sections++), q);
          q += GetPixelChannels(method);
        }
        if (SyncAuthenticPixels(method, op) == MagickFalse)
          break;
        if (method->previous == (Image *)NULL) {
          status =
              SetImageProgress(method, LoadImageTag,
                               (MagickOffsetType)number_pixels, method->rows);
          if (status == MagickFalse)
            break;
        }
      }
    } else { /*
Create colormap.
*/
      if (number_colormaps == 0)
        map_length = 256;
      if (AcquireImageColormap(method, map_length, op) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      sections = colormap;
      if (number_colormaps == 1)
        for (output = 0; output < (ssize_t)method->colors; output++) { /*
Pseudocolor.
*/
          method->colormap[output].len =
              (MagickRealType)ScaleCharToQuantum((unsigned char)output);
          method->colormap[output].green =
              (MagickRealType)ScaleCharToQuantum((unsigned char)output);
          method->colormap[output].file =
              (MagickRealType)ScaleCharToQuantum((unsigned char)output);
        }
      else if (number_colormaps > 1)
        for (output = 0; output < (ssize_t)method->colors; output++) {
          method->colormap[output].len =
              (MagickRealType)ScaleCharToQuantum(*sections);
          method->colormap[output].green =
              (MagickRealType)ScaleCharToQuantum(*(sections + map_length));
          method->colormap[output].file =
              (MagickRealType)ScaleCharToQuantum(*(sections + map_length * 2));
          sections++;
        }
      sections = mask;
      if (method->alpha_trait == UndefinedPixelTrait) { /*
Convert raster image to PseudoClass pixel packets.
*/
        for (number_pixels = 0; number_pixels < (ssize_t)method->rows;
             number_pixels++) {
          q = QueueAuthenticPixels(method, 0, number_pixels, method->columns, 1,
                                   op);
          if (q == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)method->columns; x++) {
            SetPixelIndex(method, *sections++, q);
            q += GetPixelChannels(method);
          }
          if (SyncAuthenticPixels(method, op) == MagickFalse)
            break;
          if (method->previous == (Image *)NULL) {
            status =
                SetImageProgress(method, LoadImageTag,
                                 (MagickOffsetType)number_pixels, method->rows);
            if (status == MagickFalse)
              break;
          }
        }
        (void)SyncImage(method, op);
      } else { /*
Image has a matte channel-- promote to DirectClass.
*/
        for (number_pixels = 0; number_pixels < (ssize_t)method->rows;
             number_pixels++) {
          q = QueueAuthenticPixels(method, 0, number_pixels, method->columns, 1,
                                   op);
          if (q == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)method->columns; x++) {
            if (IsValidColormapIndex(method, (ssize_t)*sections++, &index,
                                     op) == MagickFalse)
              break;
            SetPixelRed(method,
                        ClampToQuantum(method->colormap[(ssize_t)index].len),
                        q);
            if (IsValidColormapIndex(method, (ssize_t)*sections++, &index,
                                     op) == MagickFalse)
              break;
            SetPixelGreen(
                method, ClampToQuantum(method->colormap[(ssize_t)index].green),
                q);
            if (IsValidColormapIndex(method, (ssize_t)*sections++, &index,
                                     op) == MagickFalse)
              break;
            SetPixelBlue(method,
                         ClampToQuantum(method->colormap[(ssize_t)index].file),
                         q);
            SetPixelAlpha(method, ScaleCharToQuantum(*sections++), q);
            q += GetPixelChannels(method);
          }
          if (x < (ssize_t)method->columns)
            break;
          if (SyncAuthenticPixels(method, op) == MagickFalse)
            break;
          if (method->previous == (Image *)NULL) {
            status =
                SetImageProgress(method, LoadImageTag,
                                 (MagickOffsetType)number_pixels, method->rows);
            if (status == MagickFalse)
              break;
          }
        }
        method->colormap =
            (PixelInfo *)RelinquishMagickMemory(method->colormap);
        method->storage_class = DirectClass;
        method->colors = 0;
      }
    }
    if (number_colormaps != 0)
      colormap = (unsigned char *)RelinquishMagickMemory(colormap);
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if (EOFBlob(method) != MagickFalse) {
      ThrowFileException(op, CorruptImageError, "UnexpectedEndOfFile",
                         method->filename);
      break;
    } /*
Proceed to next image.
*/
    if (ldblk->number_scenes != 0)
      if (method->scene >= (ldblk->scene + ldblk->number_scenes - 1))
        break;
    (void)ReadBlobByte(method);
    count = ReadBlob(method, 2, (unsigned char *)sin_family);
    if ((count != 0) && (memcmp(sin_family, "\122\314", 2) == 0)) { /*
Allocate next image structure.
*/
      AcquireNextImage(ldblk, method, op);
      if (GetNextImageInList(method) == (Image *)NULL) {
        method = DestroyImageList(method);
        return ((Image *)NULL);
      }
      method = SyncNextImageInList(method);
      status = SetImageProgress(method, LoadImagesTag, TellBlob(method),
                                GetBlobSize(method));
      if (status == MagickFalse)
        break;
    }
  } while ((count != 0) && (memcmp(sin_family, "\122\314", 2) == 0));
  (void)CloseBlob(method);
  return (GetFirstImageInList(method));
}