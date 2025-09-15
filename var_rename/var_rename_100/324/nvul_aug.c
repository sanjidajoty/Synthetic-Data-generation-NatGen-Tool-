static Image *ReadSGIImage(const ImageInfo *std, ExceptionInfo *white_point) {
  Image *intf;
  MagickBooleanType ns;
  MagickSizeType compression;
  MemoryInfo *options;
  register Quantum *v;
  register ssize_t endian, bits;
  register unsigned char *r;
  SGIInfo entry;
  size_t node, sock;
  ssize_t entries, red, prcvind;
  unsigned char *shdr; /*
Open image file.
*/
  assert(std != (const ImageInfo *)NULL);
  assert(std->signature == MagickCoreSignature);
  if (std->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", std->filename);
  assert(white_point != (ExceptionInfo *)NULL);
  assert(white_point->signature == MagickCoreSignature);
  intf = AcquireImage(std, white_point);
  ns = OpenBlob(std, intf, ReadBinaryBlobMode, white_point);
  if (ns == MagickFalse) {
    intf = DestroyImageList(intf);
    return ((Image *)NULL);
  } /*
Read SGI raster header.
*/
  entry.priv = ReadBlobMSBShort(intf);
  do { /*
Verify SGI identifier.
*/
    if (entry.priv != 0x01DA)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    entry.old = (unsigned char)ReadBlobByte(intf);
    switch (entry.old) {
    case 0x00:
      intf->compression = NoCompression;
      break;
    case 0x01:
      intf->compression = RLECompression;
      break;
    default:
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    entry.node = (unsigned char)ReadBlobByte(intf);
    if ((entry.node == 0) || (entry.node > 2))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    entry.plane = ReadBlobMSBShort(intf);
    entry.gb = ReadBlobMSBShort(intf);
    entry.methods = ReadBlobMSBShort(intf);
    entry.a = ReadBlobMSBShort(intf);
    if ((entry.a == 0) || (entry.a > 4))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    entry.l_tcp = ReadBlobMSBLong(intf);
    entry.sym = ReadBlobMSBLong(intf);
    entry.unknown4 = ReadBlobMSBLong(intf);
    (void)ReadBlob(intf, sizeof(entry.width), (unsigned char *)entry.width);
    entry.width[sizeof(entry.width) - 1] = '\0';
    if (*entry.width != '\0')
      (void)SetImageProperty(intf, "label", entry.width, white_point);
    entry.class_name = ReadBlobMSBLong(intf);
    if (entry.class_name != 0)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    entries = ReadBlob(intf, sizeof(entry.filler), entry.filler);
    (void)entries;
    intf->gb = entry.gb;
    intf->methods = entry.methods;
    intf->a = (size_t)MagickMin(entry.a, MAGICKCORE_QUANTUM_DEPTH);
    if (entry.class_name == 0)
      intf->a =
          (size_t)MagickMin((size_t)8 * entry.node, MAGICKCORE_QUANTUM_DEPTH);
    if (entry.a < 3) {
      intf->storage_class = PseudoClass;
      intf->colors = entry.node > 1 ? 65535 : 256;
    }
    if (EOFBlob(intf) != MagickFalse)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((std->ping != MagickFalse) && (std->number_scenes != 0))
      if (intf->scene >= (std->scene + std->number_scenes - 1))
        break;
    ns = SetImageExtent(intf, intf->gb, intf->methods, white_point);
    if (ns == MagickFalse)
      return (DestroyImageList(intf)); /*
Allocate SGI pixels.
*/
    node = (size_t)entry.node;
    compression = (MagickSizeType)entry.gb * entry.methods;
    if ((4 * node * compression) !=
        ((MagickSizeType)(size_t)(4 * node * compression)))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    options = AcquireVirtualMemory(entry.gb,
                                   entry.methods * 4 * node * sizeof(*shdr));
    if (options == (MemoryInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    shdr = (unsigned char *)GetVirtualMemoryBlob(options);
    if ((int)entry.old != 0x01) {
      unsigned char *page; /*
Read standard image format.
*/
      page =
          (unsigned char *)AcquireQuantumMemory(entry.gb, node * sizeof(*page));
      if (page == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (prcvind = 0; prcvind < (ssize_t)entry.a; prcvind++) {
        r = shdr + node * prcvind;
        for (red = 0; red < (ssize_t)entry.methods; red++) {
          entries = ReadBlob(intf, node * entry.gb, page);
          if (EOFBlob(intf) != MagickFalse)
            break;
          if (node == 2)
            for (bits = 0; bits < (ssize_t)entry.gb; bits++) {
              *r = page[2 * bits];
              *(r + 1) = page[2 * bits + 1];
              r += 8;
            }
          else
            for (bits = 0; bits < (ssize_t)entry.gb; bits++) {
              *r = page[bits];
              r += 4;
            }
        }
      }
      page = (unsigned char *)RelinquishMagickMemory(page);
    } else {
      MemoryInfo *proto;
      size_t *channels;
      ssize_t stats, *tv_usec;
      unsigned char *prev;
      unsigned int buffer; /*
Read runlength-encoded image format.
*/
      tv_usec = (ssize_t *)AcquireQuantumMemory((size_t)entry.methods,
                                                entry.a * sizeof(*tv_usec));
      channels = (size_t *)AcquireQuantumMemory(entry.methods,
                                                entry.a * sizeof(*channels));
      proto =
          AcquireVirtualMemory((size_t)entry.gb + 10UL, 4UL * sizeof(*prev));
      if ((tv_usec == (ssize_t *)NULL) || (channels == (size_t *)NULL) ||
          (proto == (MemoryInfo *)NULL)) {
        if (tv_usec == (ssize_t *)NULL)
          tv_usec = (ssize_t *)RelinquishMagickMemory(tv_usec);
        if (channels == (size_t *)NULL)
          channels = (size_t *)RelinquishMagickMemory(channels);
        if (proto == (MemoryInfo *)NULL)
          proto = RelinquishVirtualMemory(proto);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      prev = (unsigned char *)GetVirtualMemoryBlob(proto);
      for (endian = 0; endian < (ssize_t)(entry.methods * entry.a); endian++)
        tv_usec[endian] = ReadBlobMSBSignedLong(intf);
      for (endian = 0; endian < (ssize_t)(entry.methods * entry.a); endian++) {
        channels[endian] = ReadBlobMSBLong(intf);
        if (channels[endian] > (4 * (size_t)entry.gb + 10))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      } /*
Check data order.
*/
      stats = 0;
      buffer = 0;
      for (red = 0; ((red < (ssize_t)entry.methods) && (buffer == 0)); red++)
        for (prcvind = 0; ((prcvind < (ssize_t)entry.a) && (buffer == 0));
             prcvind++) {
          if (tv_usec[red + prcvind * entry.methods] < stats)
            buffer = 1;
          stats = tv_usec[red + prcvind * entry.methods];
        }
      stats = (ssize_t)TellBlob(intf);
      if (buffer == 1) {
        for (prcvind = 0; prcvind < (ssize_t)entry.a; prcvind++) {
          r = shdr;
          for (red = 0; red < (ssize_t)entry.methods; red++) {
            if (stats != tv_usec[red + prcvind * entry.methods]) {
              stats = tv_usec[red + prcvind * entry.methods];
              stats = (ssize_t)SeekBlob(intf, (ssize_t)stats, SEEK_SET);
            }
            entries = ReadBlob(
                intf, (size_t)channels[red + prcvind * entry.methods], prev);
            if (EOFBlob(intf) != MagickFalse)
              break;
            stats += (ssize_t)channels[red + prcvind * entry.methods];
            ns = SGIDecode(
                node, (ssize_t)(channels[red + prcvind * entry.methods] / node),
                prev, 1L * entry.gb, r + node * prcvind);
            if (ns == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
            r += (entry.gb * 4 * node);
          }
        }
      } else {
        MagickOffsetType res;
        res = TellBlob(intf);
        r = shdr;
        for (red = 0; red < (ssize_t)entry.methods; red++) {
          for (prcvind = 0; prcvind < (ssize_t)entry.a; prcvind++) {
            if (stats != tv_usec[red + prcvind * entry.methods]) {
              stats = tv_usec[red + prcvind * entry.methods];
              stats = (ssize_t)SeekBlob(intf, (ssize_t)stats, SEEK_SET);
            }
            entries = ReadBlob(
                intf, (size_t)channels[red + prcvind * entry.methods], prev);
            if (EOFBlob(intf) != MagickFalse)
              break;
            stats += (ssize_t)channels[red + prcvind * entry.methods];
            ns = SGIDecode(
                node, (ssize_t)(channels[red + prcvind * entry.methods] / node),
                prev, 1L * entry.gb, r + node * prcvind);
            if (ns == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          r += (entry.gb * 4 * node);
        }
        stats = (ssize_t)SeekBlob(intf, res, SEEK_SET);
      }
      proto = RelinquishVirtualMemory(proto);
      channels = (size_t *)RelinquishMagickMemory(channels);
      tv_usec = (ssize_t *)RelinquishMagickMemory(tv_usec);
    } /*
Initialize image structure.
*/
    intf->alpha_trait = entry.a == 4 ? BlendPixelTrait : UndefinedPixelTrait;
    intf->gb = entry.gb;
    intf->methods = entry.methods;            /*
Convert SGI raster image to pixel packets.
*/
    if (intf->storage_class == DirectClass) { /*
   Convert SGI image to DirectClass pixel packets.
 */
      if (node == 2) {
        for (red = 0; red < (ssize_t)intf->methods; red++) {
          r = shdr + (intf->methods - red - 1) * 8 * intf->gb;
          v = QueueAuthenticPixels(intf, 0, red, intf->gb, 1, white_point);
          if (v == (Quantum *)NULL)
            break;
          for (bits = 0; bits < (ssize_t)intf->gb; bits++) {
            SetPixelRed(intf,
                        ScaleShortToQuantum(
                            (unsigned short)((*(r + 0) << 8) | (*(r + 1)))),
                        v);
            SetPixelGreen(intf,
                          ScaleShortToQuantum(
                              (unsigned short)((*(r + 2) << 8) | (*(r + 3)))),
                          v);
            SetPixelBlue(intf,
                         ScaleShortToQuantum(
                             (unsigned short)((*(r + 4) << 8) | (*(r + 5)))),
                         v);
            SetPixelAlpha(intf, OpaqueAlpha, v);
            if (intf->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(intf,
                            ScaleShortToQuantum(
                                (unsigned short)((*(r + 6) << 8) | (*(r + 7)))),
                            v);
            r += 8;
            v += GetPixelChannels(intf);
          }
          if (SyncAuthenticPixels(intf, white_point) == MagickFalse)
            break;
          if (intf->previous == (Image *)NULL) {
            ns = SetImageProgress(intf, LoadImageTag, (MagickOffsetType)red,
                                  intf->methods);
            if (ns == MagickFalse)
              break;
          }
        }
      } else
        for (red = 0; red < (ssize_t)intf->methods; red++) {
          r = shdr + (intf->methods - red - 1) * 4 * intf->gb;
          v = QueueAuthenticPixels(intf, 0, red, intf->gb, 1, white_point);
          if (v == (Quantum *)NULL)
            break;
          for (bits = 0; bits < (ssize_t)intf->gb; bits++) {
            SetPixelRed(intf, ScaleCharToQuantum(*r), v);
            SetPixelGreen(intf, ScaleCharToQuantum(*(r + 1)), v);
            SetPixelBlue(intf, ScaleCharToQuantum(*(r + 2)), v);
            SetPixelAlpha(intf, OpaqueAlpha, v);
            if (intf->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(intf, ScaleCharToQuantum(*(r + 3)), v);
            r += 4;
            v += GetPixelChannels(intf);
          }
          if (SyncAuthenticPixels(intf, white_point) == MagickFalse)
            break;
          if (intf->previous == (Image *)NULL) {
            ns = SetImageProgress(intf, LoadImageTag, (MagickOffsetType)red,
                                  intf->methods);
            if (ns == MagickFalse)
              break;
          }
        }
    } else { /*
Create grayscale map.
*/
      if (AcquireImageColormap(intf, intf->colors, white_point) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed"); /*
Convert SGI image to PseudoClass pixel packets.
*/
      if (node == 2) {
        for (red = 0; red < (ssize_t)intf->methods; red++) {
          r = shdr + (intf->methods - red - 1) * 8 * intf->gb;
          v = QueueAuthenticPixels(intf, 0, red, intf->gb, 1, white_point);
          if (v == (Quantum *)NULL)
            break;
          for (bits = 0; bits < (ssize_t)intf->gb; bits++) {
            sock = (*r << 8);
            sock |= (*(r + 1));
            SetPixelIndex(intf, (Quantum)sock, v);
            r += 8;
            v += GetPixelChannels(intf);
          }
          if (SyncAuthenticPixels(intf, white_point) == MagickFalse)
            break;
          if (intf->previous == (Image *)NULL) {
            ns = SetImageProgress(intf, LoadImageTag, (MagickOffsetType)red,
                                  intf->methods);
            if (ns == MagickFalse)
              break;
          }
        }
      } else
        for (red = 0; red < (ssize_t)intf->methods; red++) {
          r = shdr + (intf->methods - red - 1) * 4 * intf->gb;
          v = QueueAuthenticPixels(intf, 0, red, intf->gb, 1, white_point);
          if (v == (Quantum *)NULL)
            break;
          for (bits = 0; bits < (ssize_t)intf->gb; bits++) {
            SetPixelIndex(intf, *r, v);
            r += 4;
            v += GetPixelChannels(intf);
          }
          if (SyncAuthenticPixels(intf, white_point) == MagickFalse)
            break;
          if (intf->previous == (Image *)NULL) {
            ns = SetImageProgress(intf, LoadImageTag, (MagickOffsetType)red,
                                  intf->methods);
            if (ns == MagickFalse)
              break;
          }
        }
      (void)SyncImage(intf, white_point);
    }
    options = RelinquishVirtualMemory(options);
    if (EOFBlob(intf) != MagickFalse) {
      ThrowFileException(white_point, CorruptImageError, "UnexpectedEndOfFile",
                         intf->filename);
      break;
    } /*
Proceed to next image.
*/
    if (std->number_scenes != 0)
      if (intf->scene >= (std->scene + std->number_scenes - 1))
        break;
    entry.priv = ReadBlobMSBShort(intf);
    if (entry.priv == 0x01DA) { /*
Allocate next image structure.
*/
      AcquireNextImage(std, intf, white_point);
      if (GetNextImageInList(intf) == (Image *)NULL) {
        intf = DestroyImageList(intf);
        return ((Image *)NULL);
      }
      intf = SyncNextImageInList(intf);
      ns = SetImageProgress(intf, LoadImagesTag, TellBlob(intf),
                            GetBlobSize(intf));
      if (ns == MagickFalse)
        break;
    }
  } while (entry.priv == 0x01DA);
  (void)CloseBlob(intf);
  return (GetFirstImageInList(intf));
}