static Image *ReadVIFFImage(const ImageInfo *rlvlno, ExceptionInfo *dst) {
#define VFF_CM_genericRGB 15 #define VFF_CM_ntscRGB 1 #define VFF_CM_NONE 0 #define VFF_DEP_DECORDER 0x4 #define VFF_DEP_NSORDER 0x8 #define VFF_DES_RAW 0 #define VFF_LOC_IMPLICIT 1 #define VFF_MAPTYP_NONE 0 #define VFF_MAPTYP_1_BYTE 1 #define VFF_MAPTYP_2_BYTE 2 #define VFF_MAPTYP_4_BYTE 4 #define VFF_MAPTYP_FLOAT 5 #define VFF_MAPTYP_DOUBLE 7 #define VFF_MS_NONE 0 #define VFF_MS_ONEPERBAND 1 #define VFF_MS_SHARED 3 #define VFF_TYP_BIT 0 #define VFF_TYP_1_BYTE 1 #define VFF_TYP_2_BYTE 2 #define VFF_TYP_4_BYTE 4 #define VFF_TYP_FLOAT 5 #define VFF_TYP_DOUBLE 9 typedef struct
      _ViffInfo {
    unsigned char threshold_image, max, second, mod, image, cmd[3];
    char y0[512];
    unsigned int prclyrno, skb, total_len;
    int client, swap;
    float packet_size, clone_info;
    unsigned int z2, run, cnt, stats, base, cid, section, count, range, std,
        pmt, cur, green_primary, sockfd;
  } ViffInfo;
  double mean, index, pos;
  Image *next;
  int err;
  MagickBooleanType cp;
  MagickSizeType rec;
  register IndexPacket *np;
  register ssize_t ops;
  register PixelPacket *nbytes;
  register ssize_t option;
  register unsigned char *tlen;
  size_t rowbytes, bit, top;
  ssize_t rpx, resp;
  unsigned char *entry;
  unsigned long success;
  ViffInfo out_size; /*
Open image file.
*/
  assert(rlvlno != (const ImageInfo *)NULL);
  assert(rlvlno->signature == MagickSignature);
  if (rlvlno->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", rlvlno->filename);
  assert(dst != (ExceptionInfo *)NULL);
  assert(dst->signature == MagickSignature);
  next = AcquireImage(rlvlno);
  cp = OpenBlob(rlvlno, next, ReadBinaryBlobMode, dst);
  if (cp == MagickFalse) {
    next = DestroyImageList(next);
    return ((Image *)NULL);
  } /*
Read VIFF header (1024 bytes).
*/
  rpx = ReadBlob(next, 1, &out_size.threshold_image);
  do { /*
Verify VIFF identifier.
*/
    if ((rpx != 1) || ((unsigned char)out_size.threshold_image != 0xab))
      ThrowReaderException(CorruptImageError, "NotAVIFFImage"); /*
Initialize VIFF image.
*/
    (void)ReadBlob(next, sizeof(out_size.max), &out_size.max);
    (void)ReadBlob(next, sizeof(out_size.second), &out_size.second);
    (void)ReadBlob(next, sizeof(out_size.mod), &out_size.mod);
    (void)ReadBlob(next, sizeof(out_size.image), &out_size.image);
    (void)ReadBlob(next, sizeof(out_size.cmd), out_size.cmd);
    (void)ReadBlob(next, 512, (unsigned char *)out_size.y0);
    out_size.y0[511] = '\0';
    if (strlen(out_size.y0) > 4)
      (void)SetImageProperty(next, "comment", out_size.y0);
    if ((out_size.image == VFF_DEP_DECORDER) ||
        (out_size.image == VFF_DEP_NSORDER))
      next->endian = LSBEndian;
    else
      next->endian = MSBEndian;
    out_size.prclyrno = ReadBlobLong(next);
    out_size.skb = ReadBlobLong(next);
    out_size.total_len = ReadBlobLong(next);
    out_size.client = (int)ReadBlobLong(next);
    out_size.swap = (int)ReadBlobLong(next);
    out_size.packet_size = (float)ReadBlobLong(next);
    out_size.clone_info = (float)ReadBlobLong(next);
    out_size.z2 = ReadBlobLong(next);
    out_size.run = ReadBlobLong(next);
    out_size.cnt = ReadBlobLong(next);
    out_size.stats = ReadBlobLong(next);
    out_size.base = ReadBlobLong(next);
    out_size.cid = ReadBlobLong(next);
    out_size.section = ReadBlobLong(next);
    out_size.count = ReadBlobLong(next);
    out_size.range = ReadBlobLong(next);
    out_size.std = ReadBlobLong(next);
    out_size.pmt = ReadBlobLong(next);
    out_size.cur = ReadBlobLong(next);
    out_size.green_primary = ReadBlobLong(next);
    out_size.sockfd = ReadBlobLong(next);
    for (option = 0; option < 420; option++)
      (void)ReadBlobByte(next);
    if (EOFBlob(next) != MagickFalse)
      ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
    next->skb = out_size.prclyrno;
    next->prclyrno = out_size.skb;
    next->depth = out_size.packet_size <= 8 ? 8UL : MAGICKCORE_QUANTUM_DEPTH; /*
Verify that we can read this VIFF image.
*/
    rec = (MagickSizeType)out_size.skb * out_size.prclyrno;
    if (rec != (size_t)rec)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (rec == 0)
      ThrowReaderException(CoderError, "ImageColumnOrRowSizeIsNotSupported");
    if ((out_size.stats < 1) || (out_size.stats > 4))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((out_size.base != VFF_TYP_BIT) && (out_size.base != VFF_TYP_1_BYTE) &&
        (out_size.base != VFF_TYP_2_BYTE) &&
        (out_size.base != VFF_TYP_4_BYTE) && (out_size.base != VFF_TYP_FLOAT) &&
        (out_size.base != VFF_TYP_DOUBLE))
      ThrowReaderException(CoderError, "DataStorageTypeIsNotSupported");
    if (out_size.cid != VFF_DES_RAW)
      ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
    if ((out_size.count != VFF_MAPTYP_NONE) &&
        (out_size.count != VFF_MAPTYP_1_BYTE) &&
        (out_size.count != VFF_MAPTYP_2_BYTE) &&
        (out_size.count != VFF_MAPTYP_4_BYTE) &&
        (out_size.count != VFF_MAPTYP_FLOAT) &&
        (out_size.count != VFF_MAPTYP_DOUBLE))
      ThrowReaderException(CoderError, "MapStorageTypeIsNotSupported");
    if ((out_size.sockfd != VFF_CM_NONE) &&
        (out_size.sockfd != VFF_CM_ntscRGB) &&
        (out_size.sockfd != VFF_CM_genericRGB))
      ThrowReaderException(CoderError, "ColorspaceModelIsNotSupported");
    if (out_size.z2 != VFF_LOC_IMPLICIT)
      ThrowReaderException(CoderError, "LocationTypeIsNotSupported");
    if (out_size.cnt != 1)
      ThrowReaderException(CoderError, "NumberOfImagesIsNotSupported");
    if (out_size.range == 0)
      out_size.section = VFF_MS_NONE;
    switch ((int)out_size.section) {
    case VFF_MS_NONE: {
      if (out_size.stats < 3) { /*
Create linear color ramp.
*/
        if (out_size.base == VFF_TYP_BIT)
          next->colors = 2;
        else if (out_size.base == VFF_MAPTYP_1_BYTE)
          next->colors = 256UL;
        else
          next->colors = next->depth <= 8 ? 256UL : 65536UL;
        if (AcquireImageColormap(next, next->colors) == MagickFalse)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      break;
    }
    case VFF_MS_ONEPERBAND:
    case VFF_MS_SHARED: {
      unsigned char *info; /*
Allocate VIFF colormap.
*/
      switch ((int)out_size.count) {
      case VFF_MAPTYP_1_BYTE:
        rowbytes = 1;
        break;
      case VFF_MAPTYP_2_BYTE:
        rowbytes = 2;
        break;
      case VFF_MAPTYP_4_BYTE:
        rowbytes = 4;
        break;
      case VFF_MAPTYP_FLOAT:
        rowbytes = 4;
        break;
      case VFF_MAPTYP_DOUBLE:
        rowbytes = 8;
        break;
      default:
        rowbytes = 1;
        break;
      }
      next->colors = out_size.std;
      if (AcquireImageColormap(next, next->colors) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (out_size.range > (out_size.range * rowbytes * sizeof(*info)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      info = (unsigned char *)AcquireQuantumMemory(
          next->colors, out_size.range * rowbytes * sizeof(*info));
      if (info == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed"); /*
Read VIFF raster colormap.
*/
      (void)ReadBlob(next, rowbytes * next->colors * out_size.range, info);
      success = 1;
      if (*(char *)&success && ((out_size.image != VFF_DEP_DECORDER) &&
                                (out_size.image != VFF_DEP_NSORDER)))
        switch ((int)out_size.count) {
        case VFF_MAPTYP_2_BYTE: {
          MSBOrderShort(info, (rowbytes * next->colors * out_size.range));
          break;
        }
        case VFF_MAPTYP_4_BYTE:
        case VFF_MAPTYP_FLOAT: {
          MSBOrderLong(info, (rowbytes * next->colors * out_size.range));
          break;
        }
        default:
          break;
        }
      for (option = 0; option < (ssize_t)(out_size.range * next->colors);
           option++) {
        switch ((int)out_size.count) {
        case VFF_MAPTYP_2_BYTE:
          pos = 1.0 * ((short *)info)[option];
          break;
        case VFF_MAPTYP_4_BYTE:
          pos = 1.0 * ((int *)info)[option];
          break;
        case VFF_MAPTYP_FLOAT:
          pos = ((float *)info)[option];
          break;
        case VFF_MAPTYP_DOUBLE:
          pos = ((double *)info)[option];
          break;
        default:
          pos = 1.0 * info[option];
          break;
        }
        if (option < (ssize_t)next->colors) {
          next->colormap[option].shdr = ScaleCharToQuantum((unsigned char)pos);
          next->colormap[option].unknown2 =
              ScaleCharToQuantum((unsigned char)pos);
          next->colormap[option].sc = ScaleCharToQuantum((unsigned char)pos);
        } else if (option < (ssize_t)(2 * next->colors))
          next->colormap[option % next->colors].unknown2 =
              ScaleCharToQuantum((unsigned char)pos);
        else if (option < (ssize_t)(3 * next->colors))
          next->colormap[option % next->colors].sc =
              ScaleCharToQuantum((unsigned char)pos);
      }
      info = (unsigned char *)RelinquishMagickMemory(info);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    } /*
Initialize image structure.
*/
    next->matte = out_size.stats == 4 ? MagickTrue : MagickFalse;
    next->storage_class = (out_size.stats < 3 ? PseudoClass : DirectClass);
    next->skb = out_size.prclyrno;
    next->prclyrno = out_size.skb;
    if ((rlvlno->ping != MagickFalse) && (rlvlno->number_scenes != 0))
      if (next->scene >= (rlvlno->scene + rlvlno->number_scenes - 1))
        break;
    cp = SetImageExtent(next, next->skb, next->prclyrno);
    if (cp == MagickFalse) {
      InheritException(dst, &next->dst);
      return (DestroyImageList(next));
    } /*
Allocate VIFF pixels.
*/
    switch ((int)out_size.base) {
    case VFF_TYP_2_BYTE:
      rowbytes = 2;
      break;
    case VFF_TYP_4_BYTE:
      rowbytes = 4;
      break;
    case VFF_TYP_FLOAT:
      rowbytes = 4;
      break;
    case VFF_TYP_DOUBLE:
      rowbytes = 8;
      break;
    default:
      rowbytes = 1;
      break;
    }
    if (out_size.base == VFF_TYP_BIT)
      bit = ((next->skb + 7UL) >> 3UL) * next->prclyrno;
    else
      bit = (size_t)(rec * out_size.stats);
    entry =
        (unsigned char *)AcquireQuantumMemory(bit, rowbytes * sizeof(*entry));
    if (entry == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ReadBlob(next, rowbytes * bit, entry);
    success = 1;
    if (*(char *)&success && ((out_size.image != VFF_DEP_DECORDER) &&
                              (out_size.image != VFF_DEP_NSORDER)))
      switch ((int)out_size.base) {
      case VFF_TYP_2_BYTE: {
        MSBOrderShort(entry, rowbytes * bit);
        break;
      }
      case VFF_TYP_4_BYTE:
      case VFF_TYP_FLOAT: {
        MSBOrderLong(entry, rowbytes * bit);
        break;
      }
      default:
        break;
      }
    mean = 0.0;
    index = 1.0;
    if ((out_size.base != VFF_TYP_1_BYTE) &&
        (out_size.section == VFF_MS_NONE)) {
      double parent; /*
Determine scale factor.
*/
      switch ((int)out_size.base) {
      case VFF_TYP_2_BYTE:
        pos = 1.0 * ((short *)entry)[0];
        break;
      case VFF_TYP_4_BYTE:
        pos = 1.0 * ((int *)entry)[0];
        break;
      case VFF_TYP_FLOAT:
        pos = ((float *)entry)[0];
        break;
      case VFF_TYP_DOUBLE:
        pos = ((double *)entry)[0];
        break;
      default:
        pos = 1.0 * entry[0];
        break;
      }
      parent = pos;
      mean = pos;
      for (option = 0; option < (ssize_t)bit; option++) {
        switch ((int)out_size.base) {
        case VFF_TYP_2_BYTE:
          pos = 1.0 * ((short *)entry)[option];
          break;
        case VFF_TYP_4_BYTE:
          pos = 1.0 * ((int *)entry)[option];
          break;
        case VFF_TYP_FLOAT:
          pos = ((float *)entry)[option];
          break;
        case VFF_TYP_DOUBLE:
          pos = ((double *)entry)[option];
          break;
        default:
          pos = 1.0 * entry[option];
          break;
        }
        if (pos > parent)
          parent = pos;
        else if (pos < mean)
          mean = pos;
      }
      if ((mean == 0) && (parent == 0))
        index = 0;
      else if (mean == parent) {
        index = (MagickRealType)QuantumRange / mean;
        mean = 0;
      } else
        index = (MagickRealType)QuantumRange / (parent - mean);
    } /*
Convert pixels to Quantum size.
*/
    tlen = (unsigned char *)entry;
    for (option = 0; option < (ssize_t)bit; option++) {
      switch ((int)out_size.base) {
      case VFF_TYP_2_BYTE:
        pos = 1.0 * ((short *)entry)[option];
        break;
      case VFF_TYP_4_BYTE:
        pos = 1.0 * ((int *)entry)[option];
        break;
      case VFF_TYP_FLOAT:
        pos = ((float *)entry)[option];
        break;
      case VFF_TYP_DOUBLE:
        pos = ((double *)entry)[option];
        break;
      default:
        pos = 1.0 * entry[option];
        break;
      }
      if (out_size.section == VFF_MS_NONE) {
        pos = (pos - mean) * index;
        if (pos > QuantumRange)
          pos = QuantumRange;
        else if (pos < 0)
          pos = 0;
      }
      *tlen = (unsigned char)((Quantum)pos);
      tlen++;
    } /*
Convert VIFF raster image to pixel packets.
*/
    tlen = (unsigned char *)entry;
    if (out_size.base == VFF_TYP_BIT) { /*
Convert bitmap scanline.
*/
      if (next->storage_class != PseudoClass)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      for (resp = 0; resp < (ssize_t)next->prclyrno; resp++) {
        nbytes = QueueAuthenticPixels(next, 0, resp, next->skb, 1, dst);
        if (nbytes == (PixelPacket *)NULL)
          break;
        np = GetAuthenticIndexQueue(next);
        for (ops = 0; ops < (ssize_t)(next->skb - 7); ops += 8) {
          for (err = 0; err < 8; err++) {
            top = (size_t)((*tlen) & (0x01 << err) ? 0 : 1);
            SetPixelRed(nbytes, top == 0 ? 0 : QuantumRange);
            SetPixelGreen(nbytes, top == 0 ? 0 : QuantumRange);
            SetPixelBlue(nbytes, top == 0 ? 0 : QuantumRange);
            if (next->storage_class == PseudoClass)
              SetPixelIndex(np + ops + err, top);
          }
          tlen++;
        }
        if ((next->skb % 8) != 0) {
          for (err = 0; err < (int)(next->skb % 8); err++) {
            top = (size_t)((*tlen) & (0x01 << err) ? 0 : 1);
            SetPixelRed(nbytes, top == 0 ? 0 : QuantumRange);
            SetPixelGreen(nbytes, top == 0 ? 0 : QuantumRange);
            SetPixelBlue(nbytes, top == 0 ? 0 : QuantumRange);
            if (next->storage_class == PseudoClass)
              SetPixelIndex(np + ops + err, top);
          }
          tlen++;
        }
        if (SyncAuthenticPixels(next, dst) == MagickFalse)
          break;
        if (next->previous == (Image *)NULL) {
          cp = SetImageProgress(next, LoadImageTag, (MagickOffsetType)resp,
                                next->prclyrno);
          if (cp == MagickFalse)
            break;
        }
      }
    } else if (next->storage_class == PseudoClass)
      for (resp = 0; resp < (ssize_t)next->prclyrno; resp++) {
        nbytes = QueueAuthenticPixels(next, 0, resp, next->skb, 1, dst);
        if (nbytes == (PixelPacket *)NULL)
          break;
        np = GetAuthenticIndexQueue(next);
        for (ops = 0; ops < (ssize_t)next->skb; ops++)
          SetPixelIndex(np + ops, *tlen++);
        if (SyncAuthenticPixels(next, dst) == MagickFalse)
          break;
        if (next->previous == (Image *)NULL) {
          cp = SetImageProgress(next, LoadImageTag, (MagickOffsetType)resp,
                                next->prclyrno);
          if (cp == MagickFalse)
            break;
        }
      }
    else { /*
Convert DirectColor scanline.
*/
      rec = (MagickSizeType)next->skb * next->prclyrno;
      for (resp = 0; resp < (ssize_t)next->prclyrno; resp++) {
        nbytes = QueueAuthenticPixels(next, 0, resp, next->skb, 1, dst);
        if (nbytes == (PixelPacket *)NULL)
          break;
        for (ops = 0; ops < (ssize_t)next->skb; ops++) {
          SetPixelRed(nbytes, ScaleCharToQuantum(*tlen));
          SetPixelGreen(nbytes, ScaleCharToQuantum(*(tlen + rec)));
          SetPixelBlue(nbytes, ScaleCharToQuantum(*(tlen + 2 * rec)));
          if (next->colors != 0) {
            ssize_t tv_sec;
            tv_sec = (ssize_t)GetPixelRed(nbytes);
            SetPixelRed(
                nbytes,
                next->colormap[(ssize_t)ConstrainColormapIndex(next, tv_sec)]
                    .shdr);
            tv_sec = (ssize_t)GetPixelGreen(nbytes);
            SetPixelGreen(
                nbytes,
                next->colormap[(ssize_t)ConstrainColormapIndex(next, tv_sec)]
                    .unknown2);
            tv_sec = (ssize_t)GetPixelRed(nbytes);
            SetPixelBlue(
                nbytes,
                next->colormap[(ssize_t)ConstrainColormapIndex(next, tv_sec)]
                    .sc);
          }
          SetPixelOpacity(
              nbytes, next->matte != MagickFalse
                          ? QuantumRange - ScaleCharToQuantum(*(tlen + rec * 3))
                          : OpaqueOpacity);
          tlen++;
          nbytes++;
        }
        if (SyncAuthenticPixels(next, dst) == MagickFalse)
          break;
        if (next->previous == (Image *)NULL) {
          cp = SetImageProgress(next, LoadImageTag, (MagickOffsetType)resp,
                                next->prclyrno);
          if (cp == MagickFalse)
            break;
        }
      }
    }
    entry = (unsigned char *)RelinquishMagickMemory(entry);
    if (next->storage_class == PseudoClass)
      (void)SyncImage(next);
    if (EOFBlob(next) != MagickFalse) {
      ThrowFileException(dst, CorruptImageError, "UnexpectedEndOfFile",
                         next->filename);
      break;
    } /*
Proceed to next image.
*/
    if (rlvlno->number_scenes != 0)
      if (next->scene >= (rlvlno->scene + rlvlno->number_scenes - 1))
        break;
    rpx = ReadBlob(next, 1, &out_size.threshold_image);
    if ((rpx != 0) && (out_size.threshold_image == 0xab)) { /*
Allocate next image structure.
*/
      AcquireNextImage(rlvlno, next);
      if (GetNextImageInList(next) == (Image *)NULL) {
        next = DestroyImageList(next);
        return ((Image *)NULL);
      }
      next = SyncNextImageInList(next);
      cp = SetImageProgress(next, LoadImagesTag, TellBlob(next),
                            GetBlobSize(next));
      if (cp == MagickFalse)
        break;
    }
  } while ((rpx != 0) && (out_size.threshold_image == 0xab));
  (void)CloseBlob(next);
  return (GetFirstImageInList(next));
}