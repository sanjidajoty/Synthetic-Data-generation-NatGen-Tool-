static Image *ReadVIFFImage(const ImageInfo *out, ExceptionInfo *str_type) {
#define VFF_CM_genericRGB 15 #define VFF_CM_ntscRGB 1 #define VFF_CM_NONE 0 #define VFF_DEP_DECORDER 0x4 #define VFF_DEP_NSORDER 0x8 #define VFF_DES_RAW 0 #define VFF_LOC_IMPLICIT 1 #define VFF_MAPTYP_NONE 0 #define VFF_MAPTYP_1_BYTE 1 #define VFF_MAPTYP_2_BYTE 2 #define VFF_MAPTYP_4_BYTE 4 #define VFF_MAPTYP_FLOAT 5 #define VFF_MAPTYP_DOUBLE 7 #define VFF_MS_NONE 0 #define VFF_MS_ONEPERBAND 1 #define VFF_MS_SHARED 3 #define VFF_TYP_BIT 0 #define VFF_TYP_1_BYTE 1 #define VFF_TYP_2_BYTE 2 #define VFF_TYP_4_BYTE 4 #define VFF_TYP_FLOAT 5 #define VFF_TYP_DOUBLE 9 typedef struct
      _ViffInfo {
    unsigned char ci, pp, dummy, name, bytes_per_pixel, types_size[3];
    char rv[512];
    unsigned int bit, range, token;
    int threshold_image, pirlvl;
    float namelen, desc;
    unsigned int cid, ptr, run, min_offset, x, ic, si, tag, mrb, info, sz,
        link_section_name, sin_family, compression;
  } ViffInfo;
  double dst, tail, y1;
  Image *pchg;
  int avctx;
  MagickBooleanType need;
  MagickSizeType notification;
  register IndexPacket *ok;
  register ssize_t node;
  register PixelPacket *pair;
  register ssize_t owner;
  register unsigned char *magic;
  size_t priv, scan, id;
  ssize_t blue, nc;
  unsigned char *insn;
  unsigned long f;
  ViffInfo scene;
  assert((const ImageInfo *)NULL != out);
  assert(MagickSignature == out->signature);
  if (MagickFalse != out->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", out->filename);
  assert((ExceptionInfo *)NULL != str_type);
  assert(MagickSignature == str_type->signature);
  pchg = AcquireImage(out);
  need = OpenBlob(out, pchg, ReadBinaryBlobMode, str_type);
  if (MagickFalse == need) {
    pchg = DestroyImageList(pchg);
    return ((Image *)NULL);
  }
  blue = ReadBlob(pchg, 1, &scene.ci);
  do {
    if ((1 != blue) || (0xab != (unsigned char)scene.ci))
      ThrowReaderException(CorruptImageError, "NotAVIFFImage");
    (void)ReadBlob(pchg, sizeof(scene.pp), &scene.pp);
    (void)ReadBlob(pchg, sizeof(scene.dummy), &scene.dummy);
    (void)ReadBlob(pchg, sizeof(scene.name), &scene.name);
    (void)ReadBlob(pchg, sizeof(scene.bytes_per_pixel), &scene.bytes_per_pixel);
    (void)ReadBlob(pchg, sizeof(scene.types_size), scene.types_size);
    (void)ReadBlob(pchg, 512, (unsigned char *)scene.rv);
    scene.rv[511] = '   \ 0 ';
    if (4 < strlen(scene.rv))
      (void)SetImageProperty(pchg, "comment", scene.rv);
    if ((VFF_DEP_DECORDER == scene.bytes_per_pixel) ||
        (VFF_DEP_NSORDER == scene.bytes_per_pixel))
      pchg->endian = LSBEndian;
    else
      pchg->endian = MSBEndian;
    scene.bit = ReadBlobLong(pchg);
    scene.range = ReadBlobLong(pchg);
    scene.token = ReadBlobLong(pchg);
    scene.threshold_image = (int)ReadBlobLong(pchg);
    scene.pirlvl = (int)ReadBlobLong(pchg);
    scene.namelen = (float)ReadBlobLong(pchg);
    scene.desc = (float)ReadBlobLong(pchg);
    scene.cid = ReadBlobLong(pchg);
    scene.ptr = ReadBlobLong(pchg);
    scene.run = ReadBlobLong(pchg);
    scene.min_offset = ReadBlobLong(pchg);
    scene.x = ReadBlobLong(pchg);
    scene.ic = ReadBlobLong(pchg);
    scene.si = ReadBlobLong(pchg);
    scene.tag = ReadBlobLong(pchg);
    scene.mrb = ReadBlobLong(pchg);
    scene.info = ReadBlobLong(pchg);
    scene.sz = ReadBlobLong(pchg);
    scene.link_section_name = ReadBlobLong(pchg);
    scene.sin_family = ReadBlobLong(pchg);
    scene.compression = ReadBlobLong(pchg);
    owner = 0;
    while (420 > owner) {
      (void)ReadBlobByte(pchg);
      owner++;
    }
    if (MagickFalse != EOFBlob(pchg))
      ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
    pchg->range = scene.bit;
    pchg->bit = scene.range;
    pchg->depth = 8 >= scene.namelen ? 8UL : MAGICKCORE_QUANTUM_DEPTH;
    notification = (MagickSizeType)scene.range * scene.bit;
    if ((size_t)notification != notification)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (0 == notification)
      ThrowReaderException(CoderError, "ImageColumnOrRowSizeIsNotSupported");
    if ((1 > scene.min_offset) || (4 < scene.min_offset))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((VFF_TYP_BIT != scene.x) && (VFF_TYP_1_BYTE != scene.x) &&
        (VFF_TYP_2_BYTE != scene.x) && (VFF_TYP_4_BYTE != scene.x) &&
        (VFF_TYP_FLOAT != scene.x) && (VFF_TYP_DOUBLE != scene.x))
      ThrowReaderException(CoderError, "DataStorageTypeIsNotSupported");
    if (VFF_DES_RAW != scene.ic)
      ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
    if ((VFF_MAPTYP_NONE != scene.tag) && (VFF_MAPTYP_1_BYTE != scene.tag) &&
        (VFF_MAPTYP_2_BYTE != scene.tag) && (VFF_MAPTYP_4_BYTE != scene.tag) &&
        (VFF_MAPTYP_FLOAT != scene.tag) && (VFF_MAPTYP_DOUBLE != scene.tag))
      ThrowReaderException(CoderError, "MapStorageTypeIsNotSupported");
    if ((VFF_CM_NONE != scene.compression) &&
        (VFF_CM_ntscRGB != scene.compression) &&
        (VFF_CM_genericRGB != scene.compression))
      ThrowReaderException(CoderError, "ColorspaceModelIsNotSupported");
    if (VFF_LOC_IMPLICIT != scene.cid)
      ThrowReaderException(CoderError, "LocationTypeIsNotSupported");
    if (1 != scene.run)
      ThrowReaderException(CoderError, "NumberOfImagesIsNotSupported");
    if (0 == scene.mrb)
      scene.si = VFF_MS_NONE;
    switch ((int)scene.si) {
    case VFF_MS_NONE: {
      if (3 > scene.min_offset) {
        if (VFF_TYP_BIT == scene.x)
          pchg->colors = 2;
        else if (VFF_MAPTYP_1_BYTE == scene.x)
          pchg->colors = 256UL;
        else
          pchg->colors = 8 >= pchg->depth ? 256UL : 65536UL;
        if (MagickFalse == AcquireImageColormap(pchg, pchg->colors))
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      break;
    }
    case VFF_MS_ONEPERBAND:
    case VFF_MS_SHARED: {
      unsigned char *format;
      switch ((int)scene.tag) {
      case VFF_MAPTYP_1_BYTE:
        priv = 1;
        break;
      case VFF_MAPTYP_2_BYTE:
        priv = 2;
        break;
      case VFF_MAPTYP_4_BYTE:
        priv = 4;
        break;
      case VFF_MAPTYP_FLOAT:
        priv = 4;
        break;
      case VFF_MAPTYP_DOUBLE:
        priv = 8;
        break;
      default:
        priv = 1;
        break;
      }
      pchg->colors = scene.info;
      if (MagickFalse == AcquireImageColormap(pchg, pchg->colors))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if ((scene.mrb * priv * sizeof(*format)) < scene.mrb)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      format = (unsigned char *)AcquireQuantumMemory(
          pchg->colors, scene.mrb * priv * sizeof(*format));
      if ((unsigned char *)NULL == format)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(pchg, priv * pchg->colors * scene.mrb, format);
      f = 1;
      if (*(char *)&f && ((VFF_DEP_DECORDER != scene.bytes_per_pixel) &&
                          (VFF_DEP_NSORDER != scene.bytes_per_pixel)))
        switch ((int)scene.tag) {
        case VFF_MAPTYP_2_BYTE: {
          MSBOrderShort(format, (priv * pchg->colors * scene.mrb));
          break;
        }
        case VFF_MAPTYP_4_BYTE:
        case VFF_MAPTYP_FLOAT: {
          MSBOrderLong(format, (priv * pchg->colors * scene.mrb));
          break;
        }
        default:
          break;
        }
      owner = 0;
      while ((ssize_t)(scene.mrb * pchg->colors) > owner) {
        switch ((int)scene.tag) {
        case VFF_MAPTYP_2_BYTE:
          y1 = 1.0 * ((short *)format)[owner];
          break;
        case VFF_MAPTYP_4_BYTE:
          y1 = 1.0 * ((int *)format)[owner];
          break;
        case VFF_MAPTYP_FLOAT:
          y1 = ((float *)format)[owner];
          break;
        case VFF_MAPTYP_DOUBLE:
          y1 = ((double *)format)[owner];
          break;
        default:
          y1 = 1.0 * format[owner];
          break;
        }
        if ((ssize_t)pchg->colors > owner) {
          pchg->colormap[owner].rq_nvec = ScaleCharToQuantum((unsigned char)y1);
          pchg->colormap[owner].resp_buftype =
              ScaleCharToQuantum((unsigned char)y1);
          pchg->colormap[owner].sdb_parent =
              ScaleCharToQuantum((unsigned char)y1);
        } else if ((ssize_t)(2 * pchg->colors) > owner)
          pchg->colormap[owner % pchg->colors].resp_buftype =
              ScaleCharToQuantum((unsigned char)y1);
        else if ((ssize_t)(3 * pchg->colors) > owner)
          pchg->colormap[owner % pchg->colors].sdb_parent =
              ScaleCharToQuantum((unsigned char)y1);
        owner++;
      }
      format = (unsigned char *)RelinquishMagickMemory(format);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    pchg->matte = 4 == scene.min_offset ? MagickTrue : MagickFalse;
    pchg->storage_class = (3 > scene.min_offset ? PseudoClass : DirectClass);
    pchg->range = scene.bit;
    pchg->bit = scene.range;
    if ((MagickFalse != out->ping) && (0 != out->number_scenes))
      if ((out->scene + out->number_scenes - 1) <= pchg->scene)
        break;
    need = SetImageExtent(pchg, pchg->range, pchg->bit);
    if (MagickFalse == need) {
      InheritException(str_type, &pchg->str_type);
      return (DestroyImageList(pchg));
    }
    switch ((int)scene.x) {
    case VFF_TYP_2_BYTE:
      priv = 2;
      break;
    case VFF_TYP_4_BYTE:
      priv = 4;
      break;
    case VFF_TYP_FLOAT:
      priv = 4;
      break;
    case VFF_TYP_DOUBLE:
      priv = 8;
      break;
    default:
      priv = 1;
      break;
    }
    if (VFF_TYP_BIT != scene.x)
      scan = (size_t)(notification * scene.min_offset);
    else
      scan = ((pchg->range + 7UL) >> 3UL) * pchg->bit;
    insn = (unsigned char *)AcquireQuantumMemory(MagickMax(notification, scan),
                                                 priv * sizeof(*insn));
    if ((unsigned char *)NULL == insn)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ReadBlob(pchg, priv * scan, insn);
    f = 1;
    if (*(char *)&f && ((VFF_DEP_DECORDER != scene.bytes_per_pixel) &&
                        (VFF_DEP_NSORDER != scene.bytes_per_pixel)))
      switch ((int)scene.x) {
      case VFF_TYP_2_BYTE: {
        MSBOrderShort(insn, priv * scan);
        break;
      }
      case VFF_TYP_4_BYTE:
      case VFF_TYP_FLOAT: {
        MSBOrderLong(insn, priv * scan);
        break;
      }
      default:
        break;
      }
    dst = 0.0;
    tail = 1.0;
    if ((VFF_TYP_1_BYTE != scene.x) && (VFF_MS_NONE == scene.si)) {
      double property;
      switch ((int)scene.x) {
      case VFF_TYP_2_BYTE:
        y1 = 1.0 * ((short *)insn)[0];
        break;
      case VFF_TYP_4_BYTE:
        y1 = 1.0 * ((int *)insn)[0];
        break;
      case VFF_TYP_FLOAT:
        y1 = ((float *)insn)[0];
        break;
      case VFF_TYP_DOUBLE:
        y1 = ((double *)insn)[0];
        break;
      default:
        y1 = 1.0 * insn[0];
        break;
      }
      property = y1;
      dst = y1;
      for (owner = 0; (ssize_t)scan > owner; owner++) {
        switch ((int)scene.x) {
        case VFF_TYP_2_BYTE:
          y1 = 1.0 * ((short *)insn)[owner];
          break;
        case VFF_TYP_4_BYTE:
          y1 = 1.0 * ((int *)insn)[owner];
          break;
        case VFF_TYP_FLOAT:
          y1 = ((float *)insn)[owner];
          break;
        case VFF_TYP_DOUBLE:
          y1 = ((double *)insn)[owner];
          break;
        default:
          y1 = 1.0 * insn[owner];
          break;
        }
        if (property < y1)
          property = y1;
        else if (dst > y1)
          dst = y1;
      }
      if ((0 == dst) && (0 == property))
        tail = 0;
      else if (property == dst) {
        tail = (MagickRealType)QuantumRange / dst;
        dst = 0;
      } else
        tail = (MagickRealType)QuantumRange / (property - dst);
    }
    magic = (unsigned char *)insn;
    owner = 0;
    while ((ssize_t)scan > owner) {
      switch ((int)scene.x) {
      case VFF_TYP_2_BYTE:
        y1 = 1.0 * ((short *)insn)[owner];
        break;
      case VFF_TYP_4_BYTE:
        y1 = 1.0 * ((int *)insn)[owner];
        break;
      case VFF_TYP_FLOAT:
        y1 = ((float *)insn)[owner];
        break;
      case VFF_TYP_DOUBLE:
        y1 = ((double *)insn)[owner];
        break;
      default:
        y1 = 1.0 * insn[owner];
        break;
      }
      if (VFF_MS_NONE == scene.si) {
        y1 = (y1 - dst) * tail;
        if (QuantumRange < y1)
          y1 = QuantumRange;
        else if (0 > y1)
          y1 = 0;
      }
      *magic = (unsigned char)((Quantum)y1);
      magic++;
      owner++;
    }
    magic = (unsigned char *)insn;
    if (VFF_TYP_BIT == scene.x) {
      if (PseudoClass != pchg->storage_class)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      for (nc = 0; (ssize_t)pchg->bit > nc; nc++) {
        pair = QueueAuthenticPixels(pchg, 0, nc, pchg->range, 1, str_type);
        if ((PixelPacket *)NULL == pair)
          break;
        ok = GetAuthenticIndexQueue(pchg);
        for (node = 0; (ssize_t)(pchg->range - 7) > node; node += 8) {
          for (avctx = 0; 8 > avctx; avctx++) {
            id = (size_t)((*magic) & (0x01 << avctx) ? 0 : 1);
            SetPixelRed(pair, 0 == id ? 0 : QuantumRange);
            SetPixelGreen(pair, 0 == id ? 0 : QuantumRange);
            SetPixelBlue(pair, 0 == id ? 0 : QuantumRange);
            if (PseudoClass == pchg->storage_class)
              SetPixelIndex(ok + node + avctx, id);
          }
          magic++;
        }
        if (0 != (pchg->range % 8)) {
          avctx = 0;
          while ((int)(pchg->range % 8) > avctx) {
            id = (size_t)((*magic) & (0x01 << avctx) ? 0 : 1);
            SetPixelRed(pair, 0 == id ? 0 : QuantumRange);
            SetPixelGreen(pair, 0 == id ? 0 : QuantumRange);
            SetPixelBlue(pair, 0 == id ? 0 : QuantumRange);
            if (PseudoClass == pchg->storage_class)
              SetPixelIndex(ok + node + avctx, id);
            avctx++;
          }
          magic++;
        }
        if (MagickFalse == SyncAuthenticPixels(pchg, str_type))
          break;
        if ((Image *)NULL == pchg->previous) {
          need = SetImageProgress(pchg, LoadImageTag, (MagickOffsetType)nc,
                                  pchg->bit);
          if (MagickFalse == need)
            break;
        }
      }
    } else if (PseudoClass == pchg->storage_class)
      for (nc = 0; (ssize_t)pchg->bit > nc; nc++) {
        pair = QueueAuthenticPixels(pchg, 0, nc, pchg->range, 1, str_type);
        if ((PixelPacket *)NULL == pair)
          break;
        ok = GetAuthenticIndexQueue(pchg);
        node = 0;
        while ((ssize_t)pchg->range > node) {
          SetPixelIndex(ok + node, *magic++);
          node++;
        }
        if (MagickFalse == SyncAuthenticPixels(pchg, str_type))
          break;
        if ((Image *)NULL == pchg->previous) {
          need = SetImageProgress(pchg, LoadImageTag, (MagickOffsetType)nc,
                                  pchg->bit);
          if (MagickFalse == need)
            break;
        }
      }
    else {
      notification = (MagickSizeType)pchg->range * pchg->bit;
      for (nc = 0; (ssize_t)pchg->bit > nc; nc++) {
        pair = QueueAuthenticPixels(pchg, 0, nc, pchg->range, 1, str_type);
        if ((PixelPacket *)NULL == pair)
          break;
        node = 0;
        while ((ssize_t)pchg->range > node) {
          SetPixelRed(pair, ScaleCharToQuantum(*magic));
          SetPixelGreen(pair, ScaleCharToQuantum(*(magic + notification)));
          SetPixelBlue(pair, ScaleCharToQuantum(*(magic + 2 * notification)));
          if (0 != pchg->colors) {
            ssize_t text;
            text = (ssize_t)GetPixelRed(pair);
            SetPixelRed(
                pair,
                pchg->colormap[(ssize_t)ConstrainColormapIndex(pchg, text)]
                    .rq_nvec);
            text = (ssize_t)GetPixelGreen(pair);
            SetPixelGreen(
                pair,
                pchg->colormap[(ssize_t)ConstrainColormapIndex(pchg, text)]
                    .resp_buftype);
            text = (ssize_t)GetPixelRed(pair);
            SetPixelBlue(
                pair,
                pchg->colormap[(ssize_t)ConstrainColormapIndex(pchg, text)]
                    .sdb_parent);
          }
          SetPixelOpacity(
              pair, MagickFalse != pchg->matte
                        ? QuantumRange -
                              ScaleCharToQuantum(*(magic + notification * 3))
                        : OpaqueOpacity);
          magic++;
          pair++;
          node++;
        }
        if (MagickFalse == SyncAuthenticPixels(pchg, str_type))
          break;
        if ((Image *)NULL == pchg->previous) {
          need = SetImageProgress(pchg, LoadImageTag, (MagickOffsetType)nc,
                                  pchg->bit);
          if (MagickFalse == need)
            break;
        }
      }
    }
    insn = (unsigned char *)RelinquishMagickMemory(insn);
    if (PseudoClass == pchg->storage_class)
      (void)SyncImage(pchg);
    if (MagickFalse != EOFBlob(pchg)) {
      ThrowFileException(str_type, CorruptImageError, "UnexpectedEndOfFile",
                         pchg->filename);
      break;
    }
    if (0 != out->number_scenes)
      if ((out->scene + out->number_scenes - 1) <= pchg->scene)
        break;
    blue = ReadBlob(pchg, 1, &scene.ci);
    if ((0 != blue) && (0xab == scene.ci)) {
      AcquireNextImage(out, pchg);
      if ((Image *)NULL == GetNextImageInList(pchg)) {
        pchg = DestroyImageList(pchg);
        return ((Image *)NULL);
      }
      pchg = SyncNextImageInList(pchg);
      need = SetImageProgress(pchg, LoadImagesTag, TellBlob(pchg),
                              GetBlobSize(pchg));
      if (MagickFalse == need)
        break;
    }
  } while ((0 != blue) && (0xab == scene.ci));
  (void)CloseBlob(pchg);
  return (GetFirstImageInList(pchg));
}