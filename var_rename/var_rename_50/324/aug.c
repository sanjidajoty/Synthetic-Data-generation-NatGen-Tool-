static Image *ReadSGIImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  Image *image;
  MagickBooleanType status;
  MagickSizeType namelen;
  MemoryInfo *pixel_info;
  register Quantum *q;
  register ssize_t maxcount, stack;
  register unsigned char *class_name;
  SGIInfo iris_info;
  size_t bytes_per_pixel, pages;
  ssize_t xid, white_point, insn;
  unsigned char *pirlvl; /*
Open image file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  if (image_info->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  image = AcquireImage(image_info, exception);
  status = OpenBlob(image_info, image, ReadBinaryBlobMode, exception);
  if (status == MagickFalse) {
    image = DestroyImageList(image);
    return ((Image *)NULL);
  } /*
Read SGI raster header.
*/
  iris_info.magic = ReadBlobMSBShort(image);
  do { /*
Verify SGI identifier.
*/
    if (iris_info.magic != 0x01DA)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.nb_sections = (unsigned char)ReadBlobByte(image);
    switch (iris_info.nb_sections) {
    case 0x00:
      image->compression = NoCompression;
      break;
    case 0x01:
      image->compression = RLECompression;
      break;
    default:
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    iris_info.bytes_per_pixel = (unsigned char)ReadBlobByte(image);
    if ((iris_info.bytes_per_pixel == 0) || (iris_info.bytes_per_pixel > 2))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.offsets = ReadBlobMSBShort(image);
    iris_info.c = ReadBlobMSBShort(image);
    iris_info.ses = ReadBlobMSBShort(image);
    iris_info.pmt = ReadBlobMSBShort(image);
    if ((iris_info.pmt == 0) || (iris_info.pmt > 4))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    iris_info.minimum_value = ReadBlobMSBLong(image);
    iris_info.maximum_value = ReadBlobMSBLong(image);
    iris_info.red = ReadBlobMSBLong(image);
    (void)ReadBlob(image, sizeof(iris_info.name),
                   (unsigned char *)iris_info.name);
    iris_info.name[sizeof(iris_info.name) - 1] = '\0';
    if (*iris_info.name != '\0')
      (void)SetImageProperty(image, "label", iris_info.name, exception);
    iris_info.pixel_format = ReadBlobMSBLong(image);
    if (iris_info.pixel_format != 0)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    xid = ReadBlob(image, sizeof(iris_info.filler), iris_info.filler);
    (void)xid;
    image->c = iris_info.c;
    image->ses = iris_info.ses;
    image->pmt = (size_t)MagickMin(iris_info.pmt, MAGICKCORE_QUANTUM_DEPTH);
    if (iris_info.pixel_format == 0)
      image->pmt = (size_t)MagickMin((size_t)8 * iris_info.bytes_per_pixel,
                                     MAGICKCORE_QUANTUM_DEPTH);
    if (iris_info.pmt < 3) {
      image->storage_class = PseudoClass;
      image->colors = iris_info.bytes_per_pixel > 1 ? 65535 : 256;
    }
    if ((image_info->ping != MagickFalse) && (image_info->number_scenes != 0))
      if (image->scene >= (image_info->scene + image_info->number_scenes - 1))
        break;
    status = SetImageExtent(image, image->c, image->ses, exception);
    if (status == MagickFalse)
      return (DestroyImageList(image)); /*
Allocate SGI pixels.
*/
    bytes_per_pixel = (size_t)iris_info.bytes_per_pixel;
    namelen = (MagickSizeType)iris_info.c * iris_info.ses;
    if ((4 * bytes_per_pixel * namelen) !=
        ((MagickSizeType)(size_t)(4 * bytes_per_pixel * namelen)))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pixel_info = AcquireVirtualMemory(
        iris_info.c, iris_info.ses * 4 * bytes_per_pixel * sizeof(*pirlvl));
    if (pixel_info == (MemoryInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    pirlvl = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    if ((int)iris_info.nb_sections != 0x01) {
      unsigned char *columns; /*
Read standard image format.
*/
      columns = (unsigned char *)AcquireQuantumMemory(
          iris_info.c, bytes_per_pixel * sizeof(*columns));
      if (columns == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (insn = 0; insn < (ssize_t)iris_info.pmt; insn++) {
        class_name = pirlvl + bytes_per_pixel * insn;
        for (white_point = 0; white_point < (ssize_t)iris_info.ses;
             white_point++) {
          xid = ReadBlob(image, bytes_per_pixel * iris_info.c, columns);
          if (EOFBlob(image) != MagickFalse)
            break;
          if (bytes_per_pixel == 2)
            for (stack = 0; stack < (ssize_t)iris_info.c; stack++) {
              *class_name = columns[2 * stack];
              *(class_name + 1) = columns[2 * stack + 1];
              class_name += 8;
            }
          else
            for (stack = 0; stack < (ssize_t)iris_info.c; stack++) {
              *class_name = columns[stack];
              class_name += 4;
            }
        }
      }
      columns = (unsigned char *)RelinquishMagickMemory(columns);
    } else {
      MemoryInfo *packet_info;
      size_t *runlength;
      ssize_t copy, *offsets;
      unsigned char *packets;
      unsigned int duration; /*
Read runlength-encoded image format.
*/
      offsets = (ssize_t *)AcquireQuantumMemory(
          (size_t)iris_info.ses, iris_info.pmt * sizeof(*offsets));
      runlength = (size_t *)AcquireQuantumMemory(
          iris_info.ses, iris_info.pmt * sizeof(*runlength));
      packet_info = AcquireVirtualMemory((size_t)iris_info.c + 10UL,
                                         4UL * sizeof(*packets));
      if ((offsets == (ssize_t *)NULL) || (runlength == (size_t *)NULL) ||
          (packet_info == (MemoryInfo *)NULL)) {
        if (offsets == (ssize_t *)NULL)
          offsets = (ssize_t *)RelinquishMagickMemory(offsets);
        if (runlength == (size_t *)NULL)
          runlength = (size_t *)RelinquishMagickMemory(runlength);
        if (packet_info == (MemoryInfo *)NULL)
          packet_info = RelinquishVirtualMemory(packet_info);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      packets = (unsigned char *)GetVirtualMemoryBlob(packet_info);
      for (maxcount = 0; maxcount < (ssize_t)(iris_info.ses * iris_info.pmt);
           maxcount++)
        offsets[maxcount] = ReadBlobMSBSignedLong(image);
      for (maxcount = 0; maxcount < (ssize_t)(iris_info.ses * iris_info.pmt);
           maxcount++) {
        runlength[maxcount] = ReadBlobMSBLong(image);
        if (runlength[maxcount] > (4 * (size_t)iris_info.c + 10))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      } /*
Check data order.
*/
      copy = 0;
      duration = 0;
      for (white_point = 0;
           ((white_point < (ssize_t)iris_info.ses) && (duration == 0));
           white_point++)
        for (insn = 0; ((insn < (ssize_t)iris_info.pmt) && (duration == 0));
             insn++) {
          if (offsets[white_point + insn * iris_info.ses] < copy)
            duration = 1;
          copy = offsets[white_point + insn * iris_info.ses];
        }
      copy = (ssize_t)TellBlob(image);
      if (duration == 1) {
        for (insn = 0; insn < (ssize_t)iris_info.pmt; insn++) {
          class_name = pirlvl;
          for (white_point = 0; white_point < (ssize_t)iris_info.ses;
               white_point++) {
            if (copy != offsets[white_point + insn * iris_info.ses]) {
              copy = offsets[white_point + insn * iris_info.ses];
              copy = (ssize_t)SeekBlob(image, (ssize_t)copy, SEEK_SET);
            }
            xid = ReadBlob(
                image, (size_t)runlength[white_point + insn * iris_info.ses],
                packets);
            if (EOFBlob(image) != MagickFalse)
              break;
            copy += (ssize_t)runlength[white_point + insn * iris_info.ses];
            status = SGIDecode(
                bytes_per_pixel,
                (ssize_t)(runlength[white_point + insn * iris_info.ses] /
                          bytes_per_pixel),
                packets, 1L * iris_info.c, class_name + bytes_per_pixel * insn);
            if (status == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
            class_name += (iris_info.c * 4 * bytes_per_pixel);
          }
        }
      } else {
        MagickOffsetType position;
        position = TellBlob(image);
        class_name = pirlvl;
        for (white_point = 0; white_point < (ssize_t)iris_info.ses;
             white_point++) {
          for (insn = 0; insn < (ssize_t)iris_info.pmt; insn++) {
            if (copy != offsets[white_point + insn * iris_info.ses]) {
              copy = offsets[white_point + insn * iris_info.ses];
              copy = (ssize_t)SeekBlob(image, (ssize_t)copy, SEEK_SET);
            }
            xid = ReadBlob(
                image, (size_t)runlength[white_point + insn * iris_info.ses],
                packets);
            if (EOFBlob(image) != MagickFalse)
              break;
            copy += (ssize_t)runlength[white_point + insn * iris_info.ses];
            status = SGIDecode(
                bytes_per_pixel,
                (ssize_t)(runlength[white_point + insn * iris_info.ses] /
                          bytes_per_pixel),
                packets, 1L * iris_info.c, class_name + bytes_per_pixel * insn);
            if (status == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          class_name += (iris_info.c * 4 * bytes_per_pixel);
        }
        copy = (ssize_t)SeekBlob(image, position, SEEK_SET);
      }
      packet_info = RelinquishVirtualMemory(packet_info);
      runlength = (size_t *)RelinquishMagickMemory(runlength);
      offsets = (ssize_t *)RelinquishMagickMemory(offsets);
    } /*
Initialize image structure.
*/
    image->alpha_trait =
        iris_info.pmt == 4 ? BlendPixelTrait : UndefinedPixelTrait;
    image->c = iris_info.c;
    image->ses = iris_info.ses;                /*
Convert SGI raster image to pixel packets.
*/
    if (image->storage_class == DirectClass) { /*
   Convert SGI image to DirectClass pixel packets.
 */
      if (bytes_per_pixel == 2) {
        for (white_point = 0; white_point < (ssize_t)image->ses;
             white_point++) {
          class_name = pirlvl + (image->ses - white_point - 1) * 8 * image->c;
          q = QueueAuthenticPixels(image, 0, white_point, image->c, 1,
                                   exception);
          if (q == (Quantum *)NULL)
            break;
          for (stack = 0; stack < (ssize_t)image->c; stack++) {
            SetPixelRed(
                image,
                ScaleShortToQuantum((unsigned short)((*(class_name + 0) << 8) |
                                                     (*(class_name + 1)))),
                q);
            SetPixelGreen(
                image,
                ScaleShortToQuantum((unsigned short)((*(class_name + 2) << 8) |
                                                     (*(class_name + 3)))),
                q);
            SetPixelBlue(
                image,
                ScaleShortToQuantum((unsigned short)((*(class_name + 4) << 8) |
                                                     (*(class_name + 5)))),
                q);
            SetPixelAlpha(image, OpaqueAlpha, q);
            if (image->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(image,
                            ScaleShortToQuantum(
                                (unsigned short)((*(class_name + 6) << 8) |
                                                 (*(class_name + 7)))),
                            q);
            class_name += 8;
            q += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(
                image, LoadImageTag, (MagickOffsetType)white_point, image->ses);
            if (status == MagickFalse)
              break;
          }
        }
      } else
        for (white_point = 0; white_point < (ssize_t)image->ses;
             white_point++) {
          class_name = pirlvl + (image->ses - white_point - 1) * 4 * image->c;
          q = QueueAuthenticPixels(image, 0, white_point, image->c, 1,
                                   exception);
          if (q == (Quantum *)NULL)
            break;
          for (stack = 0; stack < (ssize_t)image->c; stack++) {
            SetPixelRed(image, ScaleCharToQuantum(*class_name), q);
            SetPixelGreen(image, ScaleCharToQuantum(*(class_name + 1)), q);
            SetPixelBlue(image, ScaleCharToQuantum(*(class_name + 2)), q);
            SetPixelAlpha(image, OpaqueAlpha, q);
            if (image->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(image, ScaleCharToQuantum(*(class_name + 3)), q);
            class_name += 4;
            q += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(
                image, LoadImageTag, (MagickOffsetType)white_point, image->ses);
            if (status == MagickFalse)
              break;
          }
        }
    } else { /*
Create grayscale map.
*/
      if (AcquireImageColormap(image, image->colors, exception) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed"); /*
Convert SGI image to PseudoClass pixel packets.
*/
      if (bytes_per_pixel == 2) {
        for (white_point = 0; white_point < (ssize_t)image->ses;
             white_point++) {
          class_name = pirlvl + (image->ses - white_point - 1) * 8 * image->c;
          q = QueueAuthenticPixels(image, 0, white_point, image->c, 1,
                                   exception);
          if (q == (Quantum *)NULL)
            break;
          for (stack = 0; stack < (ssize_t)image->c; stack++) {
            pages = (*class_name << 8);
            pages |= (*(class_name + 1));
            SetPixelIndex(image, (Quantum)pages, q);
            class_name += 8;
            q += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(
                image, LoadImageTag, (MagickOffsetType)white_point, image->ses);
            if (status == MagickFalse)
              break;
          }
        }
      } else
        for (white_point = 0; white_point < (ssize_t)image->ses;
             white_point++) {
          class_name = pirlvl + (image->ses - white_point - 1) * 4 * image->c;
          q = QueueAuthenticPixels(image, 0, white_point, image->c, 1,
                                   exception);
          if (q == (Quantum *)NULL)
            break;
          for (stack = 0; stack < (ssize_t)image->c; stack++) {
            SetPixelIndex(image, *class_name, q);
            class_name += 4;
            q += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, exception) == MagickFalse)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(
                image, LoadImageTag, (MagickOffsetType)white_point, image->ses);
            if (status == MagickFalse)
              break;
          }
        }
      (void)SyncImage(image, exception);
    }
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if (EOFBlob(image) != MagickFalse) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         image->filename);
      break;
    } /*
Proceed to next image.
*/
    if (image_info->number_scenes != 0)
      if (image->scene >= (image_info->scene + image_info->number_scenes - 1))
        break;
    iris_info.magic = ReadBlobMSBShort(image);
    if (iris_info.magic == 0x01DA) { /*
Allocate next image structure.
*/
      AcquireNextImage(image_info, image, exception);
      if (GetNextImageInList(image) == (Image *)NULL) {
        image = DestroyImageList(image);
        return ((Image *)NULL);
      }
      image = SyncNextImageInList(image);
      status = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                                GetBlobSize(image));
      if (status == MagickFalse)
        break;
    }
  } while (iris_info.magic == 0x01DA);
  (void)CloseBlob(image);
  return (GetFirstImageInList(image));
}