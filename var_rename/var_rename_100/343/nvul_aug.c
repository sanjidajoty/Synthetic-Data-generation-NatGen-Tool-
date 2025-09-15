static Image *ReadVIFFImage(const ImageInfo *psd_info, ExceptionInfo *index) {
#define VFF_CM_genericRGB 15 #define VFF_CM_ntscRGB 1 #define VFF_CM_NONE 0 #define VFF_DEP_DECORDER 0x4 #define VFF_DEP_NSORDER 0x8 #define VFF_DES_RAW 0 #define VFF_LOC_IMPLICIT 1 #define VFF_MAPTYP_NONE 0 #define VFF_MAPTYP_1_BYTE 1 #define VFF_MAPTYP_2_BYTE 2 #define VFF_MAPTYP_4_BYTE 4 #define VFF_MAPTYP_FLOAT 5 #define VFF_MAPTYP_DOUBLE 7 #define VFF_MS_NONE 0 #define VFF_MS_ONEPERBAND 1 #define VFF_MS_SHARED 3 #define VFF_TYP_BIT 0 #define VFF_TYP_1_BYTE 1 #define VFF_TYP_2_BYTE 2 #define VFF_TYP_4_BYTE 4 #define VFF_TYP_FLOAT 5 #define VFF_TYP_DOUBLE 9 typedef struct
      _ViffInfo {
    unsigned char passwd, ic, diff, properties, string, y0[3];
    char tmp2[512];
    unsigned int bits, exception, block;
    int client, resno;
    float marker, temp;
    unsigned int target, rsp_iov, input, zfree, iov_base, rqst, tv_usec, mod, v,
        oldval, bytes_per_pixel, params, status, request;
  } ViffInfo;
  double offs, group, pat;
  Image *scan;
  int vda_next;
  MagickBooleanType p_image;
  MagickSizeType methods;
  register IndexPacket *value;
  register ssize_t isum;
  register PixelPacket *opacity;
  register ssize_t im;
  register unsigned char *self;
  size_t read_property, ii, user_nodemask;
  ssize_t net, dummy;
  unsigned char *z2;
  unsigned long namelen;
  ViffInfo data; /*
Open image file.
*/
  assert(psd_info != (const ImageInfo *)NULL);
  assert(psd_info->signature == MagickSignature);
  if (psd_info->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         psd_info->filename);
  assert(index != (ExceptionInfo *)NULL);
  assert(index->signature == MagickSignature);
  scan = AcquireImage(psd_info);
  p_image = OpenBlob(psd_info, scan, ReadBinaryBlobMode, index);
  if (p_image == MagickFalse) {
    scan = DestroyImageList(scan);
    return ((Image *)NULL);
  } /*
Read VIFF header (1024 bytes).
*/
  net = ReadBlob(scan, 1, &data.passwd);
  do { /*
Verify VIFF identifier.
*/
    if ((net != 1) || ((unsigned char)data.passwd != 0xab))
      ThrowReaderException(CorruptImageError, "NotAVIFFImage"); /*
Initialize VIFF image.
*/
    (void)ReadBlob(scan, sizeof(data.ic), &data.ic);
    (void)ReadBlob(scan, sizeof(data.diff), &data.diff);
    (void)ReadBlob(scan, sizeof(data.properties), &data.properties);
    (void)ReadBlob(scan, sizeof(data.string), &data.string);
    (void)ReadBlob(scan, sizeof(data.y0), data.y0);
    (void)ReadBlob(scan, 512, (unsigned char *)data.tmp2);
    data.tmp2[511] = '\0';
    if (strlen(data.tmp2) > 4)
      (void)SetImageProperty(scan, "comment", data.tmp2);
    if ((data.string == VFF_DEP_DECORDER) || (data.string == VFF_DEP_NSORDER))
      scan->endian = LSBEndian;
    else
      scan->endian = MSBEndian;
    data.bits = ReadBlobLong(scan);
    data.exception = ReadBlobLong(scan);
    data.block = ReadBlobLong(scan);
    data.client = (int)ReadBlobLong(scan);
    data.resno = (int)ReadBlobLong(scan);
    data.marker = (float)ReadBlobLong(scan);
    data.temp = (float)ReadBlobLong(scan);
    data.target = ReadBlobLong(scan);
    data.rsp_iov = ReadBlobLong(scan);
    data.input = ReadBlobLong(scan);
    data.zfree = ReadBlobLong(scan);
    data.iov_base = ReadBlobLong(scan);
    data.rqst = ReadBlobLong(scan);
    data.tv_usec = ReadBlobLong(scan);
    data.mod = ReadBlobLong(scan);
    data.v = ReadBlobLong(scan);
    data.oldval = ReadBlobLong(scan);
    data.bytes_per_pixel = ReadBlobLong(scan);
    data.params = ReadBlobLong(scan);
    data.status = ReadBlobLong(scan);
    data.request = ReadBlobLong(scan);
    for (im = 0; im < 420; im++)
      (void)ReadBlobByte(scan);
    if (EOFBlob(scan) != MagickFalse)
      ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
    scan->exception = data.bits;
    scan->bits = data.exception;
    scan->depth = data.marker <= 8 ? 8UL : MAGICKCORE_QUANTUM_DEPTH; /*
Verify that we can read this VIFF image.
*/
    methods = (MagickSizeType)data.exception * data.bits;
    if (methods != (size_t)methods)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (methods == 0)
      ThrowReaderException(CoderError, "ImageColumnOrRowSizeIsNotSupported");
    if ((data.zfree < 1) || (data.zfree > 4))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((data.iov_base != VFF_TYP_BIT) && (data.iov_base != VFF_TYP_1_BYTE) &&
        (data.iov_base != VFF_TYP_2_BYTE) &&
        (data.iov_base != VFF_TYP_4_BYTE) && (data.iov_base != VFF_TYP_FLOAT) &&
        (data.iov_base != VFF_TYP_DOUBLE))
      ThrowReaderException(CoderError, "DataStorageTypeIsNotSupported");
    if (data.rqst != VFF_DES_RAW)
      ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
    if ((data.mod != VFF_MAPTYP_NONE) && (data.mod != VFF_MAPTYP_1_BYTE) &&
        (data.mod != VFF_MAPTYP_2_BYTE) && (data.mod != VFF_MAPTYP_4_BYTE) &&
        (data.mod != VFF_MAPTYP_FLOAT) && (data.mod != VFF_MAPTYP_DOUBLE))
      ThrowReaderException(CoderError, "MapStorageTypeIsNotSupported");
    if ((data.request != VFF_CM_NONE) && (data.request != VFF_CM_ntscRGB) &&
        (data.request != VFF_CM_genericRGB))
      ThrowReaderException(CoderError, "ColorspaceModelIsNotSupported");
    if (data.target != VFF_LOC_IMPLICIT)
      ThrowReaderException(CoderError, "LocationTypeIsNotSupported");
    if (data.input != 1)
      ThrowReaderException(CoderError, "NumberOfImagesIsNotSupported");
    if (data.v == 0)
      data.tv_usec = VFF_MS_NONE;
    switch ((int)data.tv_usec) {
    case VFF_MS_NONE: {
      if (data.zfree < 3) { /*
Create linear color ramp.
*/
        if (data.iov_base == VFF_TYP_BIT)
          scan->colors = 2;
        else if (data.iov_base == VFF_MAPTYP_1_BYTE)
          scan->colors = 256UL;
        else
          scan->colors = scan->depth <= 8 ? 256UL : 65536UL;
        if (AcquireImageColormap(scan, scan->colors) == MagickFalse)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      break;
    }
    case VFF_MS_ONEPERBAND:
    case VFF_MS_SHARED: {
      unsigned char *ref; /*
Allocate VIFF colormap.
*/
      switch ((int)data.mod) {
      case VFF_MAPTYP_1_BYTE:
        read_property = 1;
        break;
      case VFF_MAPTYP_2_BYTE:
        read_property = 2;
        break;
      case VFF_MAPTYP_4_BYTE:
        read_property = 4;
        break;
      case VFF_MAPTYP_FLOAT:
        read_property = 4;
        break;
      case VFF_MAPTYP_DOUBLE:
        read_property = 8;
        break;
      default:
        read_property = 1;
        break;
      }
      scan->colors = data.oldval;
      if (AcquireImageColormap(scan, scan->colors) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (data.v > (data.v * read_property * sizeof(*ref)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      ref = (unsigned char *)AcquireQuantumMemory(
          scan->colors, data.v * read_property * sizeof(*ref));
      if (ref == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed"); /*
Read VIFF raster colormap.
*/
      (void)ReadBlob(scan, read_property * scan->colors * data.v, ref);
      namelen = 1;
      if (*(char *)&namelen && ((data.string != VFF_DEP_DECORDER) &&
                                (data.string != VFF_DEP_NSORDER)))
        switch ((int)data.mod) {
        case VFF_MAPTYP_2_BYTE: {
          MSBOrderShort(ref, (read_property * scan->colors * data.v));
          break;
        }
        case VFF_MAPTYP_4_BYTE:
        case VFF_MAPTYP_FLOAT: {
          MSBOrderLong(ref, (read_property * scan->colors * data.v));
          break;
        }
        default:
          break;
        }
      for (im = 0; im < (ssize_t)(data.v * scan->colors); im++) {
        switch ((int)data.mod) {
        case VFF_MAPTYP_2_BYTE:
          pat = 1.0 * ((short *)ref)[im];
          break;
        case VFF_MAPTYP_4_BYTE:
          pat = 1.0 * ((int *)ref)[im];
          break;
        case VFF_MAPTYP_FLOAT:
          pat = ((float *)ref)[im];
          break;
        case VFF_MAPTYP_DOUBLE:
          pat = ((double *)ref)[im];
          break;
        default:
          pat = 1.0 * ref[im];
          break;
        }
        if (im < (ssize_t)scan->colors) {
          scan->colormap[im].msg = ScaleCharToQuantum((unsigned char)pat);
          scan->colormap[im].s = ScaleCharToQuantum((unsigned char)pat);
          scan->colormap[im].ss = ScaleCharToQuantum((unsigned char)pat);
        } else if (im < (ssize_t)(2 * scan->colors))
          scan->colormap[im % scan->colors].s =
              ScaleCharToQuantum((unsigned char)pat);
        else if (im < (ssize_t)(3 * scan->colors))
          scan->colormap[im % scan->colors].ss =
              ScaleCharToQuantum((unsigned char)pat);
      }
      ref = (unsigned char *)RelinquishMagickMemory(ref);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    } /*
Initialize image structure.
*/
    scan->matte = data.zfree == 4 ? MagickTrue : MagickFalse;
    scan->storage_class = (data.zfree < 3 ? PseudoClass : DirectClass);
    scan->exception = data.bits;
    scan->bits = data.exception;
    if ((psd_info->ping != MagickFalse) && (psd_info->number_scenes != 0))
      if (scan->scene >= (psd_info->scene + psd_info->number_scenes - 1))
        break;
    p_image = SetImageExtent(scan, scan->exception, scan->bits);
    if (p_image == MagickFalse) {
      InheritException(index, &scan->index);
      return (DestroyImageList(scan));
    } /*
Allocate VIFF pixels.
*/
    switch ((int)data.iov_base) {
    case VFF_TYP_2_BYTE:
      read_property = 2;
      break;
    case VFF_TYP_4_BYTE:
      read_property = 4;
      break;
    case VFF_TYP_FLOAT:
      read_property = 4;
      break;
    case VFF_TYP_DOUBLE:
      read_property = 8;
      break;
    default:
      read_property = 1;
      break;
    }
    if (data.iov_base == VFF_TYP_BIT)
      ii = ((scan->exception + 7UL) >> 3UL) * scan->bits;
    else
      ii = (size_t)(methods * data.zfree);
    z2 = (unsigned char *)AcquireQuantumMemory(MagickMax(methods, ii),
                                               read_property * sizeof(*z2));
    if (z2 == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ReadBlob(scan, read_property * ii, z2);
    namelen = 1;
    if (*(char *)&namelen &&
        ((data.string != VFF_DEP_DECORDER) && (data.string != VFF_DEP_NSORDER)))
      switch ((int)data.iov_base) {
      case VFF_TYP_2_BYTE: {
        MSBOrderShort(z2, read_property * ii);
        break;
      }
      case VFF_TYP_4_BYTE:
      case VFF_TYP_FLOAT: {
        MSBOrderLong(z2, read_property * ii);
        break;
      }
      default:
        break;
      }
    offs = 0.0;
    group = 1.0;
    if ((data.iov_base != VFF_TYP_1_BYTE) && (data.tv_usec == VFF_MS_NONE)) {
      double metadata; /*
Determine scale factor.
*/
      switch ((int)data.iov_base) {
      case VFF_TYP_2_BYTE:
        pat = 1.0 * ((short *)z2)[0];
        break;
      case VFF_TYP_4_BYTE:
        pat = 1.0 * ((int *)z2)[0];
        break;
      case VFF_TYP_FLOAT:
        pat = ((float *)z2)[0];
        break;
      case VFF_TYP_DOUBLE:
        pat = ((double *)z2)[0];
        break;
      default:
        pat = 1.0 * z2[0];
        break;
      }
      metadata = pat;
      offs = pat;
      for (im = 0; im < (ssize_t)ii; im++) {
        switch ((int)data.iov_base) {
        case VFF_TYP_2_BYTE:
          pat = 1.0 * ((short *)z2)[im];
          break;
        case VFF_TYP_4_BYTE:
          pat = 1.0 * ((int *)z2)[im];
          break;
        case VFF_TYP_FLOAT:
          pat = ((float *)z2)[im];
          break;
        case VFF_TYP_DOUBLE:
          pat = ((double *)z2)[im];
          break;
        default:
          pat = 1.0 * z2[im];
          break;
        }
        if (pat > metadata)
          metadata = pat;
        else if (pat < offs)
          offs = pat;
      }
      if ((offs == 0) && (metadata == 0))
        group = 0;
      else if (offs == metadata) {
        group = (MagickRealType)QuantumRange / offs;
        offs = 0;
      } else
        group = (MagickRealType)QuantumRange / (metadata - offs);
    } /*
Convert pixels to Quantum size.
*/
    self = (unsigned char *)z2;
    for (im = 0; im < (ssize_t)ii; im++) {
      switch ((int)data.iov_base) {
      case VFF_TYP_2_BYTE:
        pat = 1.0 * ((short *)z2)[im];
        break;
      case VFF_TYP_4_BYTE:
        pat = 1.0 * ((int *)z2)[im];
        break;
      case VFF_TYP_FLOAT:
        pat = ((float *)z2)[im];
        break;
      case VFF_TYP_DOUBLE:
        pat = ((double *)z2)[im];
        break;
      default:
        pat = 1.0 * z2[im];
        break;
      }
      if (data.tv_usec == VFF_MS_NONE) {
        pat = (pat - offs) * group;
        if (pat > QuantumRange)
          pat = QuantumRange;
        else if (pat < 0)
          pat = 0;
      }
      *self = (unsigned char)((Quantum)pat);
      self++;
    } /*
Convert VIFF raster image to pixel packets.
*/
    self = (unsigned char *)z2;
    if (data.iov_base == VFF_TYP_BIT) { /*
Convert bitmap scanline.
*/
      if (scan->storage_class != PseudoClass)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      for (dummy = 0; dummy < (ssize_t)scan->bits; dummy++) {
        opacity =
            QueueAuthenticPixels(scan, 0, dummy, scan->exception, 1, index);
        if (opacity == (PixelPacket *)NULL)
          break;
        value = GetAuthenticIndexQueue(scan);
        for (isum = 0; isum < (ssize_t)(scan->exception - 7); isum += 8) {
          for (vda_next = 0; vda_next < 8; vda_next++) {
            user_nodemask = (size_t)((*self) & (0x01 << vda_next) ? 0 : 1);
            SetPixelRed(opacity, user_nodemask == 0 ? 0 : QuantumRange);
            SetPixelGreen(opacity, user_nodemask == 0 ? 0 : QuantumRange);
            SetPixelBlue(opacity, user_nodemask == 0 ? 0 : QuantumRange);
            if (scan->storage_class == PseudoClass)
              SetPixelIndex(value + isum + vda_next, user_nodemask);
          }
          self++;
        }
        if ((scan->exception % 8) != 0) {
          for (vda_next = 0; vda_next < (int)(scan->exception % 8);
               vda_next++) {
            user_nodemask = (size_t)((*self) & (0x01 << vda_next) ? 0 : 1);
            SetPixelRed(opacity, user_nodemask == 0 ? 0 : QuantumRange);
            SetPixelGreen(opacity, user_nodemask == 0 ? 0 : QuantumRange);
            SetPixelBlue(opacity, user_nodemask == 0 ? 0 : QuantumRange);
            if (scan->storage_class == PseudoClass)
              SetPixelIndex(value + isum + vda_next, user_nodemask);
          }
          self++;
        }
        if (SyncAuthenticPixels(scan, index) == MagickFalse)
          break;
        if (scan->previous == (Image *)NULL) {
          p_image = SetImageProgress(scan, LoadImageTag,
                                     (MagickOffsetType)dummy, scan->bits);
          if (p_image == MagickFalse)
            break;
        }
      }
    } else if (scan->storage_class == PseudoClass)
      for (dummy = 0; dummy < (ssize_t)scan->bits; dummy++) {
        opacity =
            QueueAuthenticPixels(scan, 0, dummy, scan->exception, 1, index);
        if (opacity == (PixelPacket *)NULL)
          break;
        value = GetAuthenticIndexQueue(scan);
        for (isum = 0; isum < (ssize_t)scan->exception; isum++)
          SetPixelIndex(value + isum, *self++);
        if (SyncAuthenticPixels(scan, index) == MagickFalse)
          break;
        if (scan->previous == (Image *)NULL) {
          p_image = SetImageProgress(scan, LoadImageTag,
                                     (MagickOffsetType)dummy, scan->bits);
          if (p_image == MagickFalse)
            break;
        }
      }
    else { /*
Convert DirectColor scanline.
*/
      methods = (MagickSizeType)scan->exception * scan->bits;
      for (dummy = 0; dummy < (ssize_t)scan->bits; dummy++) {
        opacity =
            QueueAuthenticPixels(scan, 0, dummy, scan->exception, 1, index);
        if (opacity == (PixelPacket *)NULL)
          break;
        for (isum = 0; isum < (ssize_t)scan->exception; isum++) {
          SetPixelRed(opacity, ScaleCharToQuantum(*self));
          SetPixelGreen(opacity, ScaleCharToQuantum(*(self + methods)));
          SetPixelBlue(opacity, ScaleCharToQuantum(*(self + 2 * methods)));
          if (scan->colors != 0) {
            ssize_t from;
            from = (ssize_t)GetPixelRed(opacity);
            SetPixelRed(
                opacity,
                scan->colormap[(ssize_t)ConstrainColormapIndex(scan, from)]
                    .msg);
            from = (ssize_t)GetPixelGreen(opacity);
            SetPixelGreen(
                opacity,
                scan->colormap[(ssize_t)ConstrainColormapIndex(scan, from)].s);
            from = (ssize_t)GetPixelRed(opacity);
            SetPixelBlue(
                opacity,
                scan->colormap[(ssize_t)ConstrainColormapIndex(scan, from)].ss);
          }
          SetPixelOpacity(opacity, scan->matte != MagickFalse
                                       ? QuantumRange - ScaleCharToQuantum(*(
                                                            self + methods * 3))
                                       : OpaqueOpacity);
          self++;
          opacity++;
        }
        if (SyncAuthenticPixels(scan, index) == MagickFalse)
          break;
        if (scan->previous == (Image *)NULL) {
          p_image = SetImageProgress(scan, LoadImageTag,
                                     (MagickOffsetType)dummy, scan->bits);
          if (p_image == MagickFalse)
            break;
        }
      }
    }
    z2 = (unsigned char *)RelinquishMagickMemory(z2);
    if (scan->storage_class == PseudoClass)
      (void)SyncImage(scan);
    if (EOFBlob(scan) != MagickFalse) {
      ThrowFileException(index, CorruptImageError, "UnexpectedEndOfFile",
                         scan->filename);
      break;
    } /*
Proceed to next image.
*/
    if (psd_info->number_scenes != 0)
      if (scan->scene >= (psd_info->scene + psd_info->number_scenes - 1))
        break;
    net = ReadBlob(scan, 1, &data.passwd);
    if ((net != 0) && (data.passwd == 0xab)) { /*
Allocate next image structure.
*/
      AcquireNextImage(psd_info, scan);
      if (GetNextImageInList(scan) == (Image *)NULL) {
        scan = DestroyImageList(scan);
        return ((Image *)NULL);
      }
      scan = SyncNextImageInList(scan);
      p_image = SetImageProgress(scan, LoadImagesTag, TellBlob(scan),
                                 GetBlobSize(scan));
      if (p_image == MagickFalse)
        break;
    }
  } while ((net != 0) && (data.passwd == 0xab));
  (void)CloseBlob(scan);
  return (GetFirstImageInList(scan));
}