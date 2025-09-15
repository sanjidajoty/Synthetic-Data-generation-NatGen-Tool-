static Image *ReadVIFFImage(const ImageInfo *zalloc, ExceptionInfo *t) {
#define VFF_CM_genericRGB 15 #define VFF_CM_ntscRGB 1 #define VFF_CM_NONE 0 #define VFF_DEP_DECORDER 0x4 #define VFF_DEP_NSORDER 0x8 #define VFF_DES_RAW 0 #define VFF_LOC_IMPLICIT 1 #define VFF_MAPTYP_NONE 0 #define VFF_MAPTYP_1_BYTE 1 #define VFF_MAPTYP_2_BYTE 2 #define VFF_MAPTYP_4_BYTE 4 #define VFF_MAPTYP_FLOAT 5 #define VFF_MAPTYP_DOUBLE 7 #define VFF_MS_NONE 0 #define VFF_MS_ONEPERBAND 1 #define VFF_MS_SHARED 3 #define VFF_TYP_BIT 0 #define VFF_TYP_1_BYTE 1 #define VFF_TYP_2_BYTE 2 #define VFF_TYP_4_BYTE 4 #define VFF_TYP_FLOAT 5 #define VFF_TYP_DOUBLE 9 typedef struct
      _ViffInfo {
    unsigned char n, tc, sdb_verdef, data, class_name, next_image[3];
    char tag[512];
    unsigned int substream, sp, key;
    int args, rq_iov;
    float sdb_parent, pat;
    unsigned int row, packet_size, value, rowbytes, self, needle, x1, hdr,
        sections, retval, address, chunk, sin_family, image_info;
  } ViffInfo;
  double o, scanline, ref;
  Image *vda_name;
  int height;
  MagickBooleanType result;
  MagickSizeType name;
  register IndexPacket *stream;
  register ssize_t types_size;
  register PixelPacket *pixel_value;
  register ssize_t iov_len;
  register unsigned char *source;
  size_t psd_info, fs, res;
  ssize_t regs, dest;
  unsigned char *indexes;
  unsigned long pixel_info;
  ViffInfo string;
  assert((const ImageInfo *)NULL != zalloc);
  assert(MagickSignature == zalloc->signature);
  if (MagickFalse != zalloc->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", zalloc->filename);
  assert((ExceptionInfo *)NULL != t);
  assert(MagickSignature == t->signature);
  vda_name = AcquireImage(zalloc);
  result = OpenBlob(zalloc, vda_name, ReadBinaryBlobMode, t);
  if (MagickFalse == result) {
    vda_name = DestroyImageList(vda_name);
    return ((Image *)NULL);
  }
  regs = ReadBlob(vda_name, 1, &string.n);
  do {
    if ((1 != regs) || (0xab != (unsigned char)string.n))
      ThrowReaderException(CorruptImageError, "NotAVIFFImage");
    (void)ReadBlob(vda_name, sizeof(string.tc), &string.tc);
    (void)ReadBlob(vda_name, sizeof(string.sdb_verdef), &string.sdb_verdef);
    (void)ReadBlob(vda_name, sizeof(string.data), &string.data);
    (void)ReadBlob(vda_name, sizeof(string.class_name), &string.class_name);
    (void)ReadBlob(vda_name, sizeof(string.next_image), string.next_image);
    (void)ReadBlob(vda_name, 512, (unsigned char *)string.tag);
    string.tag[511] = '   \ 0 ';
    if (4 < strlen(string.tag))
      (void)SetImageProperty(vda_name, "comment", string.tag);
    if ((VFF_DEP_DECORDER == string.class_name) ||
        (VFF_DEP_NSORDER == string.class_name))
      vda_name->endian = LSBEndian;
    else
      vda_name->endian = MSBEndian;
    string.substream = ReadBlobLong(vda_name);
    string.sp = ReadBlobLong(vda_name);
    string.key = ReadBlobLong(vda_name);
    string.args = (int)ReadBlobLong(vda_name);
    string.rq_iov = (int)ReadBlobLong(vda_name);
    string.sdb_parent = (float)ReadBlobLong(vda_name);
    string.pat = (float)ReadBlobLong(vda_name);
    string.row = ReadBlobLong(vda_name);
    string.packet_size = ReadBlobLong(vda_name);
    string.value = ReadBlobLong(vda_name);
    string.rowbytes = ReadBlobLong(vda_name);
    string.self = ReadBlobLong(vda_name);
    string.needle = ReadBlobLong(vda_name);
    string.x1 = ReadBlobLong(vda_name);
    string.hdr = ReadBlobLong(vda_name);
    string.sections = ReadBlobLong(vda_name);
    string.retval = ReadBlobLong(vda_name);
    string.address = ReadBlobLong(vda_name);
    string.chunk = ReadBlobLong(vda_name);
    string.sin_family = ReadBlobLong(vda_name);
    string.image_info = ReadBlobLong(vda_name);
    iov_len = 0;
    while (420 > iov_len) {
      (void)ReadBlobByte(vda_name);
      iov_len++;
    }
    if (MagickFalse != EOFBlob(vda_name))
      ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
    vda_name->sp = string.substream;
    vda_name->substream = string.sp;
    vda_name->depth = 8 >= string.sdb_parent ? 8UL : MAGICKCORE_QUANTUM_DEPTH;
    name = (MagickSizeType)string.sp * string.substream;
    if ((size_t)name != name)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (0 == name)
      ThrowReaderException(CoderError, "ImageColumnOrRowSizeIsNotSupported");
    if ((1 > string.rowbytes) || (4 < string.rowbytes))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((VFF_TYP_BIT != string.self) && (VFF_TYP_1_BYTE != string.self) &&
        (VFF_TYP_2_BYTE != string.self) && (VFF_TYP_4_BYTE != string.self) &&
        (VFF_TYP_FLOAT != string.self) && (VFF_TYP_DOUBLE != string.self))
      ThrowReaderException(CoderError, "DataStorageTypeIsNotSupported");
    if (VFF_DES_RAW != string.needle)
      ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
    if ((VFF_MAPTYP_NONE != string.hdr) && (VFF_MAPTYP_1_BYTE != string.hdr) &&
        (VFF_MAPTYP_2_BYTE != string.hdr) &&
        (VFF_MAPTYP_4_BYTE != string.hdr) && (VFF_MAPTYP_FLOAT != string.hdr) &&
        (VFF_MAPTYP_DOUBLE != string.hdr))
      ThrowReaderException(CoderError, "MapStorageTypeIsNotSupported");
    if ((VFF_CM_NONE != string.image_info) &&
        (VFF_CM_ntscRGB != string.image_info) &&
        (VFF_CM_genericRGB != string.image_info))
      ThrowReaderException(CoderError, "ColorspaceModelIsNotSupported");
    if (VFF_LOC_IMPLICIT != string.row)
      ThrowReaderException(CoderError, "LocationTypeIsNotSupported");
    if (1 != string.value)
      ThrowReaderException(CoderError, "NumberOfImagesIsNotSupported");
    if (0 == string.sections)
      string.x1 = VFF_MS_NONE;
    switch ((int)string.x1) {
    case VFF_MS_NONE: {
      if (3 > string.rowbytes) {
        if (VFF_TYP_BIT == string.self)
          vda_name->colors = 2;
        else if (VFF_MAPTYP_1_BYTE == string.self)
          vda_name->colors = 256UL;
        else
          vda_name->colors = 8 >= vda_name->depth ? 256UL : 65536UL;
        if (MagickFalse == AcquireImageColormap(vda_name, vda_name->colors))
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      break;
    }
    case VFF_MS_ONEPERBAND:
    case VFF_MS_SHARED: {
      unsigned char *white_point;
      switch ((int)string.hdr) {
      case VFF_MAPTYP_1_BYTE:
        psd_info = 1;
        break;
      case VFF_MAPTYP_2_BYTE:
        psd_info = 2;
        break;
      case VFF_MAPTYP_4_BYTE:
        psd_info = 4;
        break;
      case VFF_MAPTYP_FLOAT:
        psd_info = 4;
        break;
      case VFF_MAPTYP_DOUBLE:
        psd_info = 8;
        break;
      default:
        psd_info = 1;
        break;
      }
      vda_name->colors = string.retval;
      if (MagickFalse == AcquireImageColormap(vda_name, vda_name->colors))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if ((string.sections * psd_info * sizeof(*white_point)) < string.sections)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      white_point = (unsigned char *)AcquireQuantumMemory(
          vda_name->colors, string.sections * psd_info * sizeof(*white_point));
      if ((unsigned char *)NULL == white_point)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(vda_name, psd_info * vda_name->colors * string.sections,
                     white_point);
      pixel_info = 1;
      if (*(char *)&pixel_info && ((VFF_DEP_DECORDER != string.class_name) &&
                                   (VFF_DEP_NSORDER != string.class_name)))
        switch ((int)string.hdr) {
        case VFF_MAPTYP_2_BYTE: {
          MSBOrderShort(white_point,
                        (psd_info * vda_name->colors * string.sections));
          break;
        }
        case VFF_MAPTYP_4_BYTE:
        case VFF_MAPTYP_FLOAT: {
          MSBOrderLong(white_point,
                       (psd_info * vda_name->colors * string.sections));
          break;
        }
        default:
          break;
        }
      for (iov_len = 0; (ssize_t)(string.sections * vda_name->colors) > iov_len;
           iov_len++) {
        switch ((int)string.hdr) {
        case VFF_MAPTYP_2_BYTE:
          ref = 1.0 * ((short *)white_point)[iov_len];
          break;
        case VFF_MAPTYP_4_BYTE:
          ref = 1.0 * ((int *)white_point)[iov_len];
          break;
        case VFF_MAPTYP_FLOAT:
          ref = ((float *)white_point)[iov_len];
          break;
        case VFF_MAPTYP_DOUBLE:
          ref = ((double *)white_point)[iov_len];
          break;
        default:
          ref = 1.0 * white_point[iov_len];
          break;
        }
        if ((ssize_t)vda_name->colors > iov_len) {
          vda_name->colormap[iov_len].aux =
              ScaleCharToQuantum((unsigned char)ref);
          vda_name->colormap[iov_len].option =
              ScaleCharToQuantum((unsigned char)ref);
          vda_name->colormap[iov_len].nc =
              ScaleCharToQuantum((unsigned char)ref);
        } else if ((ssize_t)(2 * vda_name->colors) > iov_len)
          vda_name->colormap[iov_len % vda_name->colors].option =
              ScaleCharToQuantum((unsigned char)ref);
        else if ((ssize_t)(3 * vda_name->colors) > iov_len)
          vda_name->colormap[iov_len % vda_name->colors].nc =
              ScaleCharToQuantum((unsigned char)ref);
      }
      white_point = (unsigned char *)RelinquishMagickMemory(white_point);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    vda_name->matte = 4 == string.rowbytes ? MagickTrue : MagickFalse;
    vda_name->storage_class = (3 > string.rowbytes ? PseudoClass : DirectClass);
    vda_name->sp = string.substream;
    vda_name->substream = string.sp;
    if ((MagickFalse != zalloc->ping) && (0 != zalloc->number_scenes))
      if ((zalloc->scene + zalloc->number_scenes - 1) <= vda_name->scene)
        break;
    result = SetImageExtent(vda_name, vda_name->sp, vda_name->substream);
    if (MagickFalse == result) {
      InheritException(t, &vda_name->t);
      return (DestroyImageList(vda_name));
    }
    switch ((int)string.self) {
    case VFF_TYP_2_BYTE:
      psd_info = 2;
      break;
    case VFF_TYP_4_BYTE:
      psd_info = 4;
      break;
    case VFF_TYP_FLOAT:
      psd_info = 4;
      break;
    case VFF_TYP_DOUBLE:
      psd_info = 8;
      break;
    default:
      psd_info = 1;
      break;
    }
    if (VFF_TYP_BIT != string.self)
      fs = (size_t)(name * string.rowbytes);
    else
      fs = ((vda_name->sp + 7UL) >> 3UL) * vda_name->substream;
    indexes =
        (unsigned char *)AcquireQuantumMemory(fs, psd_info * sizeof(*indexes));
    if ((unsigned char *)NULL == indexes)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ReadBlob(vda_name, psd_info * fs, indexes);
    pixel_info = 1;
    if (*(char *)&pixel_info && ((VFF_DEP_DECORDER != string.class_name) &&
                                 (VFF_DEP_NSORDER != string.class_name)))
      switch ((int)string.self) {
      case VFF_TYP_2_BYTE: {
        MSBOrderShort(indexes, psd_info * fs);
        break;
      }
      case VFF_TYP_4_BYTE:
      case VFF_TYP_FLOAT: {
        MSBOrderLong(indexes, psd_info * fs);
        break;
      }
      default:
        break;
      }
    o = 0.0;
    scanline = 1.0;
    if ((VFF_TYP_1_BYTE != string.self) && (VFF_MS_NONE == string.x1)) {
      double uid;
      switch ((int)string.self) {
      case VFF_TYP_2_BYTE:
        ref = 1.0 * ((short *)indexes)[0];
        break;
      case VFF_TYP_4_BYTE:
        ref = 1.0 * ((int *)indexes)[0];
        break;
      case VFF_TYP_FLOAT:
        ref = ((float *)indexes)[0];
        break;
      case VFF_TYP_DOUBLE:
        ref = ((double *)indexes)[0];
        break;
      default:
        ref = 1.0 * indexes[0];
        break;
      }
      uid = ref;
      o = ref;
      iov_len = 0;
      while ((ssize_t)fs > iov_len) {
        switch ((int)string.self) {
        case VFF_TYP_2_BYTE:
          ref = 1.0 * ((short *)indexes)[iov_len];
          break;
        case VFF_TYP_4_BYTE:
          ref = 1.0 * ((int *)indexes)[iov_len];
          break;
        case VFF_TYP_FLOAT:
          ref = ((float *)indexes)[iov_len];
          break;
        case VFF_TYP_DOUBLE:
          ref = ((double *)indexes)[iov_len];
          break;
        default:
          ref = 1.0 * indexes[iov_len];
          break;
        }
        if (uid < ref)
          uid = ref;
        else if (o > ref)
          o = ref;
        iov_len++;
      }
      if ((0 == o) && (0 == uid))
        scanline = 0;
      else if (uid == o) {
        scanline = (MagickRealType)QuantumRange / o;
        o = 0;
      } else
        scanline = (MagickRealType)QuantumRange / (uid - o);
    }
    source = (unsigned char *)indexes;
    iov_len = 0;
    while ((ssize_t)fs > iov_len) {
      switch ((int)string.self) {
      case VFF_TYP_2_BYTE:
        ref = 1.0 * ((short *)indexes)[iov_len];
        break;
      case VFF_TYP_4_BYTE:
        ref = 1.0 * ((int *)indexes)[iov_len];
        break;
      case VFF_TYP_FLOAT:
        ref = ((float *)indexes)[iov_len];
        break;
      case VFF_TYP_DOUBLE:
        ref = ((double *)indexes)[iov_len];
        break;
      default:
        ref = 1.0 * indexes[iov_len];
        break;
      }
      if (VFF_MS_NONE == string.x1) {
        ref = (ref - o) * scanline;
        if (QuantumRange < ref)
          ref = QuantumRange;
        else if (0 > ref)
          ref = 0;
      }
      *source = (unsigned char)((Quantum)ref);
      source++;
      iov_len++;
    }
    source = (unsigned char *)indexes;
    if (VFF_TYP_BIT == string.self) {
      if (PseudoClass != vda_name->storage_class)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      dest = 0;
      while ((ssize_t)vda_name->substream > dest) {
        pixel_value =
            QueueAuthenticPixels(vda_name, 0, dest, vda_name->sp, 1, t);
        if ((PixelPacket *)NULL == pixel_value)
          break;
        stream = GetAuthenticIndexQueue(vda_name);
        for (types_size = 0; (ssize_t)(vda_name->sp - 7) > types_size;
             types_size += 8) {
          for (height = 0; 8 > height; height++) {
            res = (size_t)((*source) & (0x01 << height) ? 0 : 1);
            SetPixelRed(pixel_value, 0 == res ? 0 : QuantumRange);
            SetPixelGreen(pixel_value, 0 == res ? 0 : QuantumRange);
            SetPixelBlue(pixel_value, 0 == res ? 0 : QuantumRange);
            if (PseudoClass == vda_name->storage_class)
              SetPixelIndex(stream + types_size + height, res);
          }
          source++;
        }
        if (0 != (vda_name->sp % 8)) {
          for (height = 0; (int)(vda_name->sp % 8) > height; height++) {
            res = (size_t)((*source) & (0x01 << height) ? 0 : 1);
            SetPixelRed(pixel_value, 0 == res ? 0 : QuantumRange);
            SetPixelGreen(pixel_value, 0 == res ? 0 : QuantumRange);
            SetPixelBlue(pixel_value, 0 == res ? 0 : QuantumRange);
            if (PseudoClass == vda_name->storage_class)
              SetPixelIndex(stream + types_size + height, res);
          }
          source++;
        }
        if (MagickFalse == SyncAuthenticPixels(vda_name, t))
          break;
        if ((Image *)NULL == vda_name->previous) {
          result =
              SetImageProgress(vda_name, LoadImageTag, (MagickOffsetType)dest,
                               vda_name->substream);
          if (MagickFalse == result)
            break;
        }
        dest++;
      }
    } else if (PseudoClass == vda_name->storage_class)
      for (dest = 0; (ssize_t)vda_name->substream > dest; dest++) {
        pixel_value =
            QueueAuthenticPixels(vda_name, 0, dest, vda_name->sp, 1, t);
        if ((PixelPacket *)NULL == pixel_value)
          break;
        stream = GetAuthenticIndexQueue(vda_name);
        for (types_size = 0; (ssize_t)vda_name->sp > types_size; types_size++)
          SetPixelIndex(stream + types_size, *source++);
        if (MagickFalse == SyncAuthenticPixels(vda_name, t))
          break;
        if ((Image *)NULL == vda_name->previous) {
          result =
              SetImageProgress(vda_name, LoadImageTag, (MagickOffsetType)dest,
                               vda_name->substream);
          if (MagickFalse == result)
            break;
        }
      }
    else {
      name = (MagickSizeType)vda_name->sp * vda_name->substream;
      dest = 0;
      while ((ssize_t)vda_name->substream > dest) {
        pixel_value =
            QueueAuthenticPixels(vda_name, 0, dest, vda_name->sp, 1, t);
        if ((PixelPacket *)NULL == pixel_value)
          break;
        for (types_size = 0; (ssize_t)vda_name->sp > types_size; types_size++) {
          SetPixelRed(pixel_value, ScaleCharToQuantum(*source));
          SetPixelGreen(pixel_value, ScaleCharToQuantum(*(source + name)));
          SetPixelBlue(pixel_value, ScaleCharToQuantum(*(source + 2 * name)));
          if (0 != vda_name->colors) {
            ssize_t quantum;
            quantum = (ssize_t)GetPixelRed(pixel_value);
            SetPixelRed(pixel_value,
                        vda_name
                            ->colormap[(ssize_t)ConstrainColormapIndex(vda_name,
                                                                       quantum)]
                            .aux);
            quantum = (ssize_t)GetPixelGreen(pixel_value);
            SetPixelGreen(pixel_value,
                          vda_name
                              ->colormap[(ssize_t)ConstrainColormapIndex(
                                  vda_name, quantum)]
                              .option);
            quantum = (ssize_t)GetPixelRed(pixel_value);
            SetPixelBlue(pixel_value,
                         vda_name
                             ->colormap[(ssize_t)ConstrainColormapIndex(
                                 vda_name, quantum)]
                             .nc);
          }
          SetPixelOpacity(pixel_value,
                          MagickFalse != vda_name->matte
                              ? QuantumRange -
                                    ScaleCharToQuantum(*(source + name * 3))
                              : OpaqueOpacity);
          source++;
          pixel_value++;
        }
        if (MagickFalse == SyncAuthenticPixels(vda_name, t))
          break;
        if ((Image *)NULL == vda_name->previous) {
          result =
              SetImageProgress(vda_name, LoadImageTag, (MagickOffsetType)dest,
                               vda_name->substream);
          if (MagickFalse == result)
            break;
        }
        dest++;
      }
    }
    indexes = (unsigned char *)RelinquishMagickMemory(indexes);
    if (PseudoClass == vda_name->storage_class)
      (void)SyncImage(vda_name);
    if (MagickFalse != EOFBlob(vda_name)) {
      ThrowFileException(t, CorruptImageError, "UnexpectedEndOfFile",
                         vda_name->filename);
      break;
    }
    if (0 != zalloc->number_scenes)
      if ((zalloc->scene + zalloc->number_scenes - 1) <= vda_name->scene)
        break;
    regs = ReadBlob(vda_name, 1, &string.n);
    if ((0 != regs) && (0xab == string.n)) {
      AcquireNextImage(zalloc, vda_name);
      if ((Image *)NULL == GetNextImageInList(vda_name)) {
        vda_name = DestroyImageList(vda_name);
        return ((Image *)NULL);
      }
      vda_name = SyncNextImageInList(vda_name);
      result = SetImageProgress(vda_name, LoadImagesTag, TellBlob(vda_name),
                                GetBlobSize(vda_name));
      if (MagickFalse == result)
        break;
    }
  } while ((0 != regs) && (0xab == string.n));
  (void)CloseBlob(vda_name);
  return (GetFirstImageInList(vda_name));
}