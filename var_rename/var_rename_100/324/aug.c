static Image *ReadSGIImage(const ImageInfo *width, ExceptionInfo *pages) {
  Image *src;
  MagickBooleanType skb;
  MagickSizeType iov;
  MemoryInfo *read_property;
  register Quantum *dexdump;
  register ssize_t position, res;
  register unsigned char *p_manager;
  SGIInfo link_section_name;
  size_t pdev, prog;
  ssize_t param, channel, pchg;
  unsigned char *nb; /*
Open image file.
*/
  assert(width != (const ImageInfo *)NULL);
  assert(width->signature == MagickCoreSignature);
  if (width->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", width->filename);
  assert(pages != (ExceptionInfo *)NULL);
  assert(pages->signature == MagickCoreSignature);
  src = AcquireImage(width, pages);
  skb = OpenBlob(width, src, ReadBinaryBlobMode, pages);
  if (skb == MagickFalse) {
    src = DestroyImageList(src);
    return ((Image *)NULL);
  } /*
Read SGI raster header.
*/
  link_section_name.bpp = ReadBlobMSBShort(src);
  do { /*
Verify SGI identifier.
*/
    if (link_section_name.bpp != 0x01DA)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    link_section_name.list = (unsigned char)ReadBlobByte(src);
    switch (link_section_name.list) {
    case 0x00:
      src->compression = NoCompression;
      break;
    case 0x01:
      src->compression = RLECompression;
      break;
    default:
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    link_section_name.pdev = (unsigned char)ReadBlobByte(src);
    if ((link_section_name.pdev == 0) || (link_section_name.pdev > 2))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    link_section_name.net = ReadBlobMSBShort(src);
    link_section_name.subtype = ReadBlobMSBShort(src);
    link_section_name.magic = ReadBlobMSBShort(src);
    link_section_name.prev = ReadBlobMSBShort(src);
    if ((link_section_name.prev == 0) || (link_section_name.prev > 4))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    link_section_name.vector = ReadBlobMSBLong(src);
    link_section_name.iov_len = ReadBlobMSBLong(src);
    link_section_name.next = ReadBlobMSBLong(src);
    (void)ReadBlob(src, sizeof(link_section_name.test),
                   (unsigned char *)link_section_name.test);
    link_section_name.test[sizeof(link_section_name.test) - 1] = '\0';
    if (*link_section_name.test != '\0')
      (void)SetImageProperty(src, "label", link_section_name.test, pages);
    link_section_name.expr = ReadBlobMSBLong(src);
    if (link_section_name.expr != 0)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    param = ReadBlob(src, sizeof(link_section_name.filler),
                     link_section_name.filler);
    (void)param;
    src->subtype = link_section_name.subtype;
    src->magic = link_section_name.magic;
    src->prev =
        (size_t)MagickMin(link_section_name.prev, MAGICKCORE_QUANTUM_DEPTH);
    if (link_section_name.expr == 0)
      src->prev = (size_t)MagickMin((size_t)8 * link_section_name.pdev,
                                    MAGICKCORE_QUANTUM_DEPTH);
    if (link_section_name.prev < 3) {
      src->storage_class = PseudoClass;
      src->colors = link_section_name.pdev > 1 ? 65535 : 256;
    }
    if ((width->ping != MagickFalse) && (width->number_scenes != 0))
      if (src->scene >= (width->scene + width->number_scenes - 1))
        break;
    skb = SetImageExtent(src, src->subtype, src->magic, pages);
    if (skb == MagickFalse)
      return (DestroyImageList(src)); /*
Allocate SGI pixels.
*/
    pdev = (size_t)link_section_name.pdev;
    iov = (MagickSizeType)link_section_name.subtype * link_section_name.magic;
    if ((4 * pdev * iov) != ((MagickSizeType)(size_t)(4 * pdev * iov)))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    read_property =
        AcquireVirtualMemory(link_section_name.subtype,
                             link_section_name.magic * 4 * pdev * sizeof(*nb));
    if (read_property == (MemoryInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    nb = (unsigned char *)GetVirtualMemoryBlob(read_property);
    if ((int)link_section_name.list != 0x01) {
      unsigned char *copy; /*
Read standard image format.
*/
      copy = (unsigned char *)AcquireQuantumMemory(link_section_name.subtype,
                                                   pdev * sizeof(*copy));
      if (copy == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      for (pchg = 0; pchg < (ssize_t)link_section_name.prev; pchg++) {
        p_manager = nb + pdev * pchg;
        for (channel = 0; channel < (ssize_t)link_section_name.magic;
             channel++) {
          param = ReadBlob(src, pdev * link_section_name.subtype, copy);
          if (EOFBlob(src) != MagickFalse)
            break;
          if (pdev == 2)
            for (res = 0; res < (ssize_t)link_section_name.subtype; res++) {
              *p_manager = copy[2 * res];
              *(p_manager + 1) = copy[2 * res + 1];
              p_manager += 8;
            }
          else
            for (res = 0; res < (ssize_t)link_section_name.subtype; res++) {
              *p_manager = copy[res];
              p_manager += 4;
            }
        }
      }
      copy = (unsigned char *)RelinquishMagickMemory(copy);
    } else {
      MemoryInfo *vstart;
      size_t *std;
      ssize_t af, *proc;
      unsigned char *pin;
      unsigned int ok; /*
Read runlength-encoded image format.
*/
      proc = (ssize_t *)AcquireQuantumMemory((size_t)link_section_name.magic,
                                             link_section_name.prev *
                                                 sizeof(*proc));
      std = (size_t *)AcquireQuantumMemory(
          link_section_name.magic, link_section_name.prev * sizeof(*std));
      vstart = AcquireVirtualMemory((size_t)link_section_name.subtype + 10UL,
                                    4UL * sizeof(*pin));
      if ((proc == (ssize_t *)NULL) || (std == (size_t *)NULL) ||
          (vstart == (MemoryInfo *)NULL)) {
        if (proc == (ssize_t *)NULL)
          proc = (ssize_t *)RelinquishMagickMemory(proc);
        if (std == (size_t *)NULL)
          std = (size_t *)RelinquishMagickMemory(std);
        if (vstart == (MemoryInfo *)NULL)
          vstart = RelinquishVirtualMemory(vstart);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      pin = (unsigned char *)GetVirtualMemoryBlob(vstart);
      for (position = 0; position < (ssize_t)(link_section_name.magic *
                                              link_section_name.prev);
           position++)
        proc[position] = ReadBlobMSBSignedLong(src);
      for (position = 0; position < (ssize_t)(link_section_name.magic *
                                              link_section_name.prev);
           position++) {
        std[position] = ReadBlobMSBLong(src);
        if (std[position] > (4 * (size_t)link_section_name.subtype + 10))
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      } /*
Check data order.
*/
      af = 0;
      ok = 0;
      for (channel = 0;
           ((channel < (ssize_t)link_section_name.magic) && (ok == 0));
           channel++)
        for (pchg = 0; ((pchg < (ssize_t)link_section_name.prev) && (ok == 0));
             pchg++) {
          if (proc[channel + pchg * link_section_name.magic] < af)
            ok = 1;
          af = proc[channel + pchg * link_section_name.magic];
        }
      af = (ssize_t)TellBlob(src);
      if (ok == 1) {
        for (pchg = 0; pchg < (ssize_t)link_section_name.prev; pchg++) {
          p_manager = nb;
          for (channel = 0; channel < (ssize_t)link_section_name.magic;
               channel++) {
            if (af != proc[channel + pchg * link_section_name.magic]) {
              af = proc[channel + pchg * link_section_name.magic];
              af = (ssize_t)SeekBlob(src, (ssize_t)af, SEEK_SET);
            }
            param = ReadBlob(
                src, (size_t)std[channel + pchg * link_section_name.magic],
                pin);
            if (EOFBlob(src) != MagickFalse)
              break;
            af += (ssize_t)std[channel + pchg * link_section_name.magic];
            skb = SGIDecode(
                pdev,
                (ssize_t)(std[channel + pchg * link_section_name.magic] / pdev),
                pin, 1L * link_section_name.subtype, p_manager + pdev * pchg);
            if (skb == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
            p_manager += (link_section_name.subtype * 4 * pdev);
          }
        }
      } else {
        MagickOffsetType exception;
        exception = TellBlob(src);
        p_manager = nb;
        for (channel = 0; channel < (ssize_t)link_section_name.magic;
             channel++) {
          for (pchg = 0; pchg < (ssize_t)link_section_name.prev; pchg++) {
            if (af != proc[channel + pchg * link_section_name.magic]) {
              af = proc[channel + pchg * link_section_name.magic];
              af = (ssize_t)SeekBlob(src, (ssize_t)af, SEEK_SET);
            }
            param = ReadBlob(
                src, (size_t)std[channel + pchg * link_section_name.magic],
                pin);
            if (EOFBlob(src) != MagickFalse)
              break;
            af += (ssize_t)std[channel + pchg * link_section_name.magic];
            skb = SGIDecode(
                pdev,
                (ssize_t)(std[channel + pchg * link_section_name.magic] / pdev),
                pin, 1L * link_section_name.subtype, p_manager + pdev * pchg);
            if (skb == MagickFalse)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          p_manager += (link_section_name.subtype * 4 * pdev);
        }
        af = (ssize_t)SeekBlob(src, exception, SEEK_SET);
      }
      vstart = RelinquishVirtualMemory(vstart);
      std = (size_t *)RelinquishMagickMemory(std);
      proc = (ssize_t *)RelinquishMagickMemory(proc);
    } /*
Initialize image structure.
*/
    src->alpha_trait =
        link_section_name.prev == 4 ? BlendPixelTrait : UndefinedPixelTrait;
    src->subtype = link_section_name.subtype;
    src->magic = link_section_name.magic;    /*
Convert SGI raster image to pixel packets.
*/
    if (src->storage_class == DirectClass) { /*
   Convert SGI image to DirectClass pixel packets.
 */
      if (pdev == 2) {
        for (channel = 0; channel < (ssize_t)src->magic; channel++) {
          p_manager = nb + (src->magic - channel - 1) * 8 * src->subtype;
          dexdump =
              QueueAuthenticPixels(src, 0, channel, src->subtype, 1, pages);
          if (dexdump == (Quantum *)NULL)
            break;
          for (res = 0; res < (ssize_t)src->subtype; res++) {
            SetPixelRed(
                src,
                ScaleShortToQuantum((unsigned short)((*(p_manager + 0) << 8) |
                                                     (*(p_manager + 1)))),
                dexdump);
            SetPixelGreen(
                src,
                ScaleShortToQuantum((unsigned short)((*(p_manager + 2) << 8) |
                                                     (*(p_manager + 3)))),
                dexdump);
            SetPixelBlue(
                src,
                ScaleShortToQuantum((unsigned short)((*(p_manager + 4) << 8) |
                                                     (*(p_manager + 5)))),
                dexdump);
            SetPixelAlpha(src, OpaqueAlpha, dexdump);
            if (src->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(
                  src,
                  ScaleShortToQuantum((unsigned short)((*(p_manager + 6) << 8) |
                                                       (*(p_manager + 7)))),
                  dexdump);
            p_manager += 8;
            dexdump += GetPixelChannels(src);
          }
          if (SyncAuthenticPixels(src, pages) == MagickFalse)
            break;
          if (src->previous == (Image *)NULL) {
            skb = SetImageProgress(src, LoadImageTag, (MagickOffsetType)channel,
                                   src->magic);
            if (skb == MagickFalse)
              break;
          }
        }
      } else
        for (channel = 0; channel < (ssize_t)src->magic; channel++) {
          p_manager = nb + (src->magic - channel - 1) * 4 * src->subtype;
          dexdump =
              QueueAuthenticPixels(src, 0, channel, src->subtype, 1, pages);
          if (dexdump == (Quantum *)NULL)
            break;
          for (res = 0; res < (ssize_t)src->subtype; res++) {
            SetPixelRed(src, ScaleCharToQuantum(*p_manager), dexdump);
            SetPixelGreen(src, ScaleCharToQuantum(*(p_manager + 1)), dexdump);
            SetPixelBlue(src, ScaleCharToQuantum(*(p_manager + 2)), dexdump);
            SetPixelAlpha(src, OpaqueAlpha, dexdump);
            if (src->alpha_trait != UndefinedPixelTrait)
              SetPixelAlpha(src, ScaleCharToQuantum(*(p_manager + 3)), dexdump);
            p_manager += 4;
            dexdump += GetPixelChannels(src);
          }
          if (SyncAuthenticPixels(src, pages) == MagickFalse)
            break;
          if (src->previous == (Image *)NULL) {
            skb = SetImageProgress(src, LoadImageTag, (MagickOffsetType)channel,
                                   src->magic);
            if (skb == MagickFalse)
              break;
          }
        }
    } else { /*
Create grayscale map.
*/
      if (AcquireImageColormap(src, src->colors, pages) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed"); /*
Convert SGI image to PseudoClass pixel packets.
*/
      if (pdev == 2) {
        for (channel = 0; channel < (ssize_t)src->magic; channel++) {
          p_manager = nb + (src->magic - channel - 1) * 8 * src->subtype;
          dexdump =
              QueueAuthenticPixels(src, 0, channel, src->subtype, 1, pages);
          if (dexdump == (Quantum *)NULL)
            break;
          for (res = 0; res < (ssize_t)src->subtype; res++) {
            prog = (*p_manager << 8);
            prog |= (*(p_manager + 1));
            SetPixelIndex(src, (Quantum)prog, dexdump);
            p_manager += 8;
            dexdump += GetPixelChannels(src);
          }
          if (SyncAuthenticPixels(src, pages) == MagickFalse)
            break;
          if (src->previous == (Image *)NULL) {
            skb = SetImageProgress(src, LoadImageTag, (MagickOffsetType)channel,
                                   src->magic);
            if (skb == MagickFalse)
              break;
          }
        }
      } else
        for (channel = 0; channel < (ssize_t)src->magic; channel++) {
          p_manager = nb + (src->magic - channel - 1) * 4 * src->subtype;
          dexdump =
              QueueAuthenticPixels(src, 0, channel, src->subtype, 1, pages);
          if (dexdump == (Quantum *)NULL)
            break;
          for (res = 0; res < (ssize_t)src->subtype; res++) {
            SetPixelIndex(src, *p_manager, dexdump);
            p_manager += 4;
            dexdump += GetPixelChannels(src);
          }
          if (SyncAuthenticPixels(src, pages) == MagickFalse)
            break;
          if (src->previous == (Image *)NULL) {
            skb = SetImageProgress(src, LoadImageTag, (MagickOffsetType)channel,
                                   src->magic);
            if (skb == MagickFalse)
              break;
          }
        }
      (void)SyncImage(src, pages);
    }
    read_property = RelinquishVirtualMemory(read_property);
    if (EOFBlob(src) != MagickFalse) {
      ThrowFileException(pages, CorruptImageError, "UnexpectedEndOfFile",
                         src->filename);
      break;
    } /*
Proceed to next image.
*/
    if (width->number_scenes != 0)
      if (src->scene >= (width->scene + width->number_scenes - 1))
        break;
    link_section_name.bpp = ReadBlobMSBShort(src);
    if (link_section_name.bpp == 0x01DA) { /*
Allocate next image structure.
*/
      AcquireNextImage(width, src, pages);
      if (GetNextImageInList(src) == (Image *)NULL) {
        src = DestroyImageList(src);
        return ((Image *)NULL);
      }
      src = SyncNextImageInList(src);
      skb =
          SetImageProgress(src, LoadImagesTag, TellBlob(src), GetBlobSize(src));
      if (skb == MagickFalse)
        break;
    }
  } while (link_section_name.bpp == 0x01DA);
  (void)CloseBlob(src);
  return (GetFirstImageInList(src));
}