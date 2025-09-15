static Image *ReadRLEImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
#define SkipLinesOp 0x01 #define SetColorOp 0x02 #define SkipPixelsOp 0x03 #define ByteDataOp 0x05 #define RunDataOp 0x06 #define EOFOp 0x07 char
      magick[12];
  Image *image;
  int opcode, operand, status;
  MagickStatusType flags;
  MagickSizeType number_pixels;
  MemoryInfo *pixel_info;
  Quantum index;
  register ssize_t x;
  register Quantum *q;
  register ssize_t i;
  register unsigned char *p;
  size_t bits_per_pixel, map_length, number_colormaps, number_planes,
      number_planes_filled, one, offset, pixel_info_length;
  ssize_t count, y;
  unsigned char background_color[256], *colormap, pixel, plane, *pixels; /*
Open image file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  image = AcquireImage(image_info, exception);
  status = OpenBlob(image_info, image, ReadBinaryBlobMode, exception);
  if (MagickFalse == status)
    return (DestroyImageList(image)); /*
Determine if this a RLE file.
*/
  count = ReadBlob(image, 2, (unsigned char *)magick);
  if ((2 != count) || (0 != memcmp(magick, "\122\314", 2)))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  do { /*
Read image header.
*/
    image->page.x = ReadBlobLSBShort(image);
    image->page.y = ReadBlobLSBShort(image);
    image->columns = ReadBlobLSBShort(image);
    image->rows = ReadBlobLSBShort(image);
    flags = (MagickStatusType)ReadBlobByte(image);
    image->alpha_trait = flags & 0x04 ? BlendPixelTrait : UndefinedPixelTrait;
    number_planes = (size_t)ReadBlobByte(image);
    bits_per_pixel = (size_t)ReadBlobByte(image);
    number_colormaps = (size_t)ReadBlobByte(image);
    map_length = (unsigned char)ReadBlobByte(image);
    if (64 <= map_length)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    one = 1;
    map_length = one << map_length;
    if ((0 == number_planes) || (2 == number_planes) || (8 != bits_per_pixel) ||
        (0 == image->columns))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if (flags & 0x02) { /*
No background color-- initialize to black.
*/
      for (i = 0; (ssize_t)number_planes > i; i++)
        background_color[i] = 0;
      (void)ReadBlobByte(image);
    } else { /*
Initialize background color.
*/
      p = background_color;
      for (i = 0; (ssize_t)number_planes > i; i++)
        *p++ = (unsigned char)ReadBlobByte(image);
    }
    if (0 == (number_planes & 0x01))
      (void)ReadBlobByte(image);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    }
    colormap = (unsigned char *)NULL;
    if (0 != number_colormaps) { /*
Read image colormaps.
*/
      colormap = (unsigned char *)AcquireQuantumMemory(
          number_colormaps, 3 * map_length * sizeof(*colormap));
      if ((unsigned char *)NULL == colormap)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      p = colormap;
      for (i = 0; (ssize_t)number_colormaps > i; i++)
        for (x = 0; (ssize_t)map_length > x; x++)
          *p++ = (unsigned char)ScaleShortToQuantum(ReadBlobLSBShort(image));
    }
    if (0 != (flags & 0x08)) {
      char *comment;
      size_t length; /*
Read image comment.
*/
      length = ReadBlobLSBShort(image);
      if (0 != length) {
        comment = (char *)AcquireQuantumMemory(length, sizeof(*comment));
        if ((char *)NULL == comment)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        count = ReadBlob(image, length - 1, (unsigned char *)comment);
        comment[length - 1] = '   \ 0 ';
        (void)SetImageProperty(image, "comment", comment, exception);
        comment = DestroyString(comment);
        if (0 == (length & 0x01))
          (void)ReadBlobByte(image);
      }
    }
    if ((MagickFalse != image_info->ping) && (0 != image_info->number_scenes))
      if ((image_info->scene + image_info->number_scenes - 1) <= image->scene)
        break;
    status = SetImageExtent(image, image->columns, image->rows, exception);
    if (MagickFalse == status)
      return (DestroyImageList(image)); /*
Allocate RLE pixels.
*/
    if (UndefinedPixelTrait != image->alpha_trait)
      number_planes++;
    number_pixels = (MagickSizeType)image->columns * image->rows;
    number_planes_filled =
        (0 == number_planes % 2) ? number_planes : number_planes + 1;
    if ((size_t)(number_pixels * number_planes_filled) !=
        (number_pixels * number_planes_filled))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixel_info_length = image->columns * image->rows * number_planes_filled;
    pixel_info = AcquireVirtualMemory(pixel_info_length, sizeof(*pixels));
    if ((MemoryInfo *)NULL == pixel_info)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixels = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    if ((flags & 0x01) && !(flags & 0x02)) {
      ssize_t j; /*
Set background color.
*/
      p = pixels;
      for (i = 0; (ssize_t)number_pixels > i; i++) {
        if (UndefinedPixelTrait == image->alpha_trait)
          for (j = 0; (ssize_t)number_planes > j; j++)
            *p++ = background_color[j];
        else {
          for (j = 0; (ssize_t)(number_planes - 1) > j; j++)
            *p++ = background_color[j];
          *p++ = 0; /* initialize matte channel */
        }
      }
    } /*
Read runlength-encoded image.
*/
    plane = 0;
    x = 0;
    y = 0;
    opcode = ReadBlobByte(image);
    do {
      switch (opcode & 0x3f) {
      case SkipLinesOp: {
        operand = ReadBlobByte(image);
        if (opcode & 0x40)
          operand = (int)ReadBlobLSBShort(image);
        x = 0;
        y += operand;
        break;
      }
      case SetColorOp: {
        operand = ReadBlobByte(image);
        plane = (unsigned char)operand;
        if (255 == plane)
          plane = (unsigned char)(number_planes - 1);
        x = 0;
        break;
      }
      case SkipPixelsOp: {
        operand = ReadBlobByte(image);
        if (opcode & 0x40)
          operand = (int)ReadBlobLSBShort(image);
        x += operand;
        break;
      }
      case ByteDataOp: {
        operand = ReadBlobByte(image);
        if (opcode & 0x40)
          operand = (int)ReadBlobLSBShort(image);
        offset = ((image->rows - y - 1) * image->columns * number_planes) +
                 x * number_planes + plane;
        operand++;
        if (pixel_info_length < offset + ((size_t)operand * number_planes)) {
          if (0 != number_colormaps)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        p = pixels + offset;
        for (i = 0; (ssize_t)operand > i; i++) {
          pixel = (unsigned char)ReadBlobByte(image);
          if (((ssize_t)image->rows > y) && ((ssize_t)image->columns > (x + i)))
            *p = pixel;
          p += number_planes;
        }
        if (operand & 0x01)
          (void)ReadBlobByte(image);
        x += operand;
        break;
      }
      case RunDataOp: {
        operand = ReadBlobByte(image);
        if (opcode & 0x40)
          operand = (int)ReadBlobLSBShort(image);
        pixel = (unsigned char)ReadBlobByte(image);
        (void)ReadBlobByte(image);
        offset = ((image->rows - y - 1) * image->columns * number_planes) +
                 x * number_planes + plane;
        operand++;
        if (pixel_info_length < offset + ((size_t)operand * number_planes)) {
          if (0 != number_colormaps)
            colormap = (unsigned char *)RelinquishMagickMemory(colormap);
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowReaderException(CorruptImageError, "UnableToReadImageData");
        }
        p = pixels + offset;
        for (i = 0; (ssize_t)operand > i; i++) {
          if (((ssize_t)image->rows > y) && ((ssize_t)image->columns > (x + i)))
            *p = pixel;
          p += number_planes;
        }
        x += operand;
        break;
      }
      default:
        break;
      }
      opcode = ReadBlobByte(image);
    } while ((EOFOp != (opcode & 0x3f)) && (EOF != opcode));
    if (0 != number_colormaps) {
      MagickStatusType mask; /*
Apply colormap affineation to image.
*/
      mask = (MagickStatusType)(map_length - 1);
      p = pixels;
      x = (ssize_t)number_planes;
      if (1 == number_colormaps)
        for (i = 0; (ssize_t)number_pixels > i; i++) {
          if (MagickFalse ==
              IsValidColormapIndex(image, *p & mask, &index, exception))
            break;
          *p = colormap[(ssize_t)index];
          p++;
        }
      else if ((3 <= number_planes) && (3 <= number_colormaps))
        for (i = 0; (ssize_t)number_pixels > i; i++)
          for (x = 0; (ssize_t)number_planes > x; x++) {
            if (MagickFalse ==
                IsValidColormapIndex(image,
                                     (size_t)(x * map_length + (*p & mask)),
                                     &index, exception))
              break;
            *p = colormap[(ssize_t)index];
            p++;
          }
      if (((ssize_t)number_pixels > i) || ((ssize_t)number_planes > x)) {
        colormap = (unsigned char *)RelinquishMagickMemory(colormap);
        pixel_info = RelinquishVirtualMemory(pixel_info);
        ThrowReaderException(CorruptImageError, "UnableToReadImageData");
      }
    }                         /*
Initialize image structure.
*/
    if (3 <= number_planes) { /*
     Convert raster image to DirectClass pixel packets.
   */
      p = pixels;
      for (y = 0; (ssize_t)image->rows > y; y++) {
        q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == q)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          SetPixelRed(image, ScaleCharToQuantum(*p++), q);
          SetPixelGreen(image, ScaleCharToQuantum(*p++), q);
          SetPixelBlue(image, ScaleCharToQuantum(*p++), q);
          if (UndefinedPixelTrait != image->alpha_trait)
            SetPixelAlpha(image, ScaleCharToQuantum(*p++), q);
          q += GetPixelChannels(image);
        }
        if (MagickFalse == SyncAuthenticPixels(image, exception))
          break;
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (MagickFalse == status)
            break;
        }
      }
    } else { /*
Create colormap.
*/
      if (0 == number_colormaps)
        map_length = 256;
      if (MagickFalse == AcquireImageColormap(image, map_length, exception))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      p = colormap;
      if (1 == number_colormaps)
        for (i = 0; (ssize_t)image->colors > i; i++) { /*
Pseudocolor.
*/
          image->colormap[i].red =
              (MagickRealType)ScaleCharToQuantum((unsigned char)i);
          image->colormap[i].green =
              (MagickRealType)ScaleCharToQuantum((unsigned char)i);
          image->colormap[i].blue =
              (MagickRealType)ScaleCharToQuantum((unsigned char)i);
        }
      else if (1 < number_colormaps)
        for (i = 0; (ssize_t)image->colors > i; i++) {
          image->colormap[i].red = (MagickRealType)ScaleCharToQuantum(*p);
          image->colormap[i].green =
              (MagickRealType)ScaleCharToQuantum(*(p + map_length));
          image->colormap[i].blue =
              (MagickRealType)ScaleCharToQuantum(*(p + map_length * 2));
          p++;
        }
      p = pixels;
      if (UndefinedPixelTrait == image->alpha_trait) { /*
Convert raster image to PseudoClass pixel packets.
*/
        for (y = 0; (ssize_t)image->rows > y; y++) {
          q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
          if ((Quantum *)NULL == q)
            break;
          for (x = 0; (ssize_t)image->columns > x; x++) {
            SetPixelIndex(image, *p++, q);
            q += GetPixelChannels(image);
          }
          if (MagickFalse == SyncAuthenticPixels(image, exception))
            break;
          if ((Image *)NULL == image->previous) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (MagickFalse == status)
              break;
          }
        }
        (void)SyncImage(image, exception);
      } else { /*
Image has a matte channel-- promote to DirectClass.
*/
        for (y = 0; (ssize_t)image->rows > y; y++) {
          q = QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
          if ((Quantum *)NULL == q)
            break;
          for (x = 0; (ssize_t)image->columns > x; x++) {
            if (MagickFalse ==
                IsValidColormapIndex(image, (ssize_t)*p++, &index, exception))
              break;
            SetPixelRed(image,
                        ClampToQuantum(image->colormap[(ssize_t)index].red), q);
            if (MagickFalse ==
                IsValidColormapIndex(image, (ssize_t)*p++, &index, exception))
              break;
            SetPixelGreen(image,
                          ClampToQuantum(image->colormap[(ssize_t)index].green),
                          q);
            if (MagickFalse ==
                IsValidColormapIndex(image, (ssize_t)*p++, &index, exception))
              break;
            SetPixelBlue(
                image, ClampToQuantum(image->colormap[(ssize_t)index].blue), q);
            SetPixelAlpha(image, ScaleCharToQuantum(*p++), q);
            q += GetPixelChannels(image);
          }
          if ((ssize_t)image->columns > x)
            break;
          if (MagickFalse == SyncAuthenticPixels(image, exception))
            break;
          if ((Image *)NULL == image->previous) {
            status = SetImageProgress(image, LoadImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (MagickFalse == status)
              break;
          }
        }
        image->colormap = (PixelInfo *)RelinquishMagickMemory(image->colormap);
        image->storage_class = DirectClass;
        image->colors = 0;
      }
    }
    if (0 != number_colormaps)
      colormap = (unsigned char *)RelinquishMagickMemory(colormap);
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if (MagickFalse != EOFBlob(image)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    } /*
Proceed to next image.
*/
    if (0 != image_info->number_scenes)
      if ((image_info->scene + image_info->number_scenes - 1) <= image->scene)
        break;
    (void)ReadBlobByte(image);
    count = ReadBlob(image, 2, (unsigned char *)magick);
    if ((0 != count) && (0 == memcmp(magick, "\122\314", 2))) { /*
Allocate next image structure.
*/
      AcquireNextImage(image_info, image, exception);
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
  } while ((0 != count) && (0 == memcmp(magick, "\122\314", 2)));
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}