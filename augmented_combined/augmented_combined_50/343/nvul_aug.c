static Image *ReadVIFFImage(const ImageInfo *image_info,
                            ExceptionInfo *exception) {
#define VFF_CM_genericRGB 15 #define VFF_CM_ntscRGB 1 #define VFF_CM_NONE 0 #define VFF_DEP_DECORDER 0x4 #define VFF_DEP_NSORDER 0x8 #define VFF_DES_RAW 0 #define VFF_LOC_IMPLICIT 1 #define VFF_MAPTYP_NONE 0 #define VFF_MAPTYP_1_BYTE 1 #define VFF_MAPTYP_2_BYTE 2 #define VFF_MAPTYP_4_BYTE 4 #define VFF_MAPTYP_FLOAT 5 #define VFF_MAPTYP_DOUBLE 7 #define VFF_MS_NONE 0 #define VFF_MS_ONEPERBAND 1 #define VFF_MS_SHARED 3 #define VFF_TYP_BIT 0 #define VFF_TYP_1_BYTE 1 #define VFF_TYP_2_BYTE 2 #define VFF_TYP_4_BYTE 4 #define VFF_TYP_FLOAT 5 #define VFF_TYP_DOUBLE 9 typedef struct
      _ViffInfo {
    unsigned char identifier, opcode, release, version, machine_dependency,
        reserve[3];
    char comment[512];
    unsigned int rows, columns, subrows;
    int fmt, y_offset;
    float x_bits_per_pixel, u;
    unsigned int location_type, location_dimension, inode, number_data_bands,
        data_storage_type, data_encode_scheme, number_pixels, map_storage_type,
        context, mm, p, map_enable, maps_per_cycle, run;
  } ViffInfo;
  double ic, oldval, value;
  Image *prcvind;
  int bit;
  MagickBooleanType tag_value;
  MagickSizeType data_size;
  register IndexPacket *state;
  register ssize_t reg;
  register PixelPacket *q;
  register ssize_t x0;
  register unsigned char *cmd;
  size_t needle, total_len, zip;
  ssize_t count, client;
  unsigned char *first;
  unsigned long lsb_first;
  ViffInfo tmp2;
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickSignature == image_info->signature);
  if (MagickFalse != image_info->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickSignature == exception->signature);
  prcvind = AcquireImage(image_info);
  tag_value = OpenBlob(image_info, prcvind, ReadBinaryBlobMode, exception);
  if (MagickFalse == tag_value) {
    prcvind = DestroyImageList(prcvind);
    return ((Image *)NULL);
  }
  count = ReadBlob(prcvind, 1, &tmp2.identifier);
  do {
    if ((1 != count) || (0xab != (unsigned char)tmp2.identifier))
      ThrowReaderException(CorruptImageError, "NotAVIFFImage");
    (void)ReadBlob(prcvind, sizeof(tmp2.opcode), &tmp2.opcode);
    (void)ReadBlob(prcvind, sizeof(tmp2.release), &tmp2.release);
    (void)ReadBlob(prcvind, sizeof(tmp2.version), &tmp2.version);
    (void)ReadBlob(prcvind, sizeof(tmp2.machine_dependency),
                   &tmp2.machine_dependency);
    (void)ReadBlob(prcvind, sizeof(tmp2.reserve), tmp2.reserve);
    (void)ReadBlob(prcvind, 512, (unsigned char *)tmp2.comment);
    tmp2.comment[511] = '   \ 0 ';
    if (4 < strlen(tmp2.comment))
      (void)SetImageProperty(prcvind, "comment", tmp2.comment);
    if ((VFF_DEP_DECORDER == tmp2.machine_dependency) ||
        (VFF_DEP_NSORDER == tmp2.machine_dependency))
      prcvind->endian = LSBEndian;
    else
      prcvind->endian = MSBEndian;
    tmp2.rows = ReadBlobLong(prcvind);
    tmp2.columns = ReadBlobLong(prcvind);
    tmp2.subrows = ReadBlobLong(prcvind);
    tmp2.fmt = (int)ReadBlobLong(prcvind);
    tmp2.y_offset = (int)ReadBlobLong(prcvind);
    tmp2.x_bits_per_pixel = (float)ReadBlobLong(prcvind);
    tmp2.u = (float)ReadBlobLong(prcvind);
    tmp2.location_type = ReadBlobLong(prcvind);
    tmp2.location_dimension = ReadBlobLong(prcvind);
    tmp2.inode = ReadBlobLong(prcvind);
    tmp2.number_data_bands = ReadBlobLong(prcvind);
    tmp2.data_storage_type = ReadBlobLong(prcvind);
    tmp2.data_encode_scheme = ReadBlobLong(prcvind);
    tmp2.number_pixels = ReadBlobLong(prcvind);
    tmp2.map_storage_type = ReadBlobLong(prcvind);
    tmp2.context = ReadBlobLong(prcvind);
    tmp2.mm = ReadBlobLong(prcvind);
    tmp2.p = ReadBlobLong(prcvind);
    tmp2.map_enable = ReadBlobLong(prcvind);
    tmp2.maps_per_cycle = ReadBlobLong(prcvind);
    tmp2.run = ReadBlobLong(prcvind);
    x0 = 0;
    while (420 > x0) {
      (void)ReadBlobByte(prcvind);
      x0++;
    }
    if (MagickFalse != EOFBlob(prcvind))
      ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
    prcvind->columns = tmp2.rows;
    prcvind->rows = tmp2.columns;
    prcvind->depth =
        8 >= tmp2.x_bits_per_pixel ? 8UL : MAGICKCORE_QUANTUM_DEPTH;
    data_size = (MagickSizeType)tmp2.columns * tmp2.rows;
    if ((size_t)data_size != data_size)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (0 == data_size)
      ThrowReaderException(CoderError, "ImageColumnOrRowSizeIsNotSupported");
    if ((1 > tmp2.number_data_bands) || (4 < tmp2.number_data_bands))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((tmp2.data_storage_type != VFF_TYP_BIT) &&
        (tmp2.data_storage_type != VFF_TYP_1_BYTE) &&
        (tmp2.data_storage_type != VFF_TYP_2_BYTE) &&
        (VFF_TYP_4_BYTE != tmp2.data_storage_type) &&
        (VFF_TYP_FLOAT != tmp2.data_storage_type) &&
        (VFF_TYP_DOUBLE != tmp2.data_storage_type))
      ThrowReaderException(CoderError, "DataStorageTypeIsNotSupported");
    if (VFF_DES_RAW != tmp2.data_encode_scheme)
      ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
    if ((tmp2.map_storage_type != VFF_MAPTYP_NONE) &&
        (tmp2.map_storage_type != VFF_MAPTYP_1_BYTE) &&
        (tmp2.map_storage_type != VFF_MAPTYP_2_BYTE) &&
        (tmp2.map_storage_type != VFF_MAPTYP_4_BYTE) &&
        (VFF_MAPTYP_FLOAT != tmp2.map_storage_type) &&
        (VFF_MAPTYP_DOUBLE != tmp2.map_storage_type))
      ThrowReaderException(CoderError, "MapStorageTypeIsNotSupported");
    if ((VFF_CM_NONE != tmp2.run) && (VFF_CM_ntscRGB != tmp2.run) &&
        (VFF_CM_genericRGB != tmp2.run))
      ThrowReaderException(CoderError, "ColorspaceModelIsNotSupported");
    if (VFF_LOC_IMPLICIT != tmp2.location_type)
      ThrowReaderException(CoderError, "LocationTypeIsNotSupported");
    if (1 != tmp2.inode)
      ThrowReaderException(CoderError, "NumberOfImagesIsNotSupported");
    if (0 == tmp2.context)
      tmp2.number_pixels = VFF_MS_NONE;
    switch ((int)tmp2.number_pixels) {
    case VFF_MS_NONE: {
      if (tmp2.number_data_bands < 3) {
        if (tmp2.data_storage_type == VFF_TYP_BIT)
          prcvind->colors = 2;
        else if (tmp2.data_storage_type == VFF_MAPTYP_1_BYTE)
          prcvind->colors = 256UL;
        else
          prcvind->colors = prcvind->depth <= 8 ? 256UL : 65536UL;
        if (AcquireImageColormap(prcvind, prcvind->colors) == MagickFalse)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      break;
    }
    case VFF_MS_ONEPERBAND:
    case VFF_MS_SHARED: {
      unsigned char *viff_colormap;
      switch ((int)tmp2.map_storage_type) {
      case VFF_MAPTYP_1_BYTE:
        needle = 1;
        break;
      case VFF_MAPTYP_2_BYTE:
        needle = 2;
        break;
      case VFF_MAPTYP_4_BYTE:
        needle = 4;
        break;
      case VFF_MAPTYP_FLOAT:
        needle = 4;
        break;
      case VFF_MAPTYP_DOUBLE:
        needle = 8;
        break;
      default:
        needle = 1;
        break;
      }
      prcvind->colors = tmp2.mm;
      if (AcquireImageColormap(prcvind, prcvind->colors) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (tmp2.context > (tmp2.context * needle * sizeof(*viff_colormap)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      viff_colormap = (unsigned char *)AcquireQuantumMemory(
          prcvind->colors, tmp2.context * needle * sizeof(*viff_colormap));
      if (viff_colormap == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(prcvind, needle * prcvind->colors * tmp2.context,
                     viff_colormap);
      lsb_first = 1;
      if (*(char *)&lsb_first &&
          ((tmp2.machine_dependency != VFF_DEP_DECORDER) &&
           (tmp2.machine_dependency != VFF_DEP_NSORDER)))
        switch ((int)tmp2.map_storage_type) {
        case VFF_MAPTYP_2_BYTE: {
          MSBOrderShort(viff_colormap,
                        (needle * prcvind->colors * tmp2.context));
          break;
        }
        case VFF_MAPTYP_4_BYTE:
        case VFF_MAPTYP_FLOAT: {
          MSBOrderLong(viff_colormap,
                       (needle * prcvind->colors * tmp2.context));
          break;
        }
        default:
          break;
        }
      x0 = 0;
      while (x0 < (ssize_t)(tmp2.context * prcvind->colors)) {
        switch ((int)tmp2.map_storage_type) {
        case VFF_MAPTYP_2_BYTE:
          value = 1.0 * ((short *)viff_colormap)[x0];
          break;
        case VFF_MAPTYP_4_BYTE:
          value = 1.0 * ((int *)viff_colormap)[x0];
          break;
        case VFF_MAPTYP_FLOAT:
          value = ((float *)viff_colormap)[x0];
          break;
        case VFF_MAPTYP_DOUBLE:
          value = ((double *)viff_colormap)[x0];
          break;
        default:
          value = 1.0 * viff_colormap[x0];
          break;
        }
        if (x0 < (ssize_t)prcvind->colors) {
          prcvind->colormap[x0].runes =
              ScaleCharToQuantum((unsigned char)value);
          prcvind->colormap[x0].green =
              ScaleCharToQuantum((unsigned char)value);
          prcvind->colormap[x0].bytes =
              ScaleCharToQuantum((unsigned char)value);
        } else if (x0 < (ssize_t)(2 * prcvind->colors))
          prcvind->colormap[x0 % prcvind->colors].green =
              ScaleCharToQuantum((unsigned char)value);
        else if (x0 < (ssize_t)(3 * prcvind->colors))
          prcvind->colormap[x0 % prcvind->colors].bytes =
              ScaleCharToQuantum((unsigned char)value);
        x0++;
      }
      viff_colormap = (unsigned char *)RelinquishMagickMemory(viff_colormap);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    prcvind->matte = 4 == tmp2.number_data_bands ? MagickTrue : MagickFalse;
    prcvind->storage_class =
        (3 > tmp2.number_data_bands ? PseudoClass : DirectClass);
    prcvind->columns = tmp2.rows;
    prcvind->rows = tmp2.columns;
    if ((MagickFalse != image_info->ping) && (0 != image_info->number_scenes))
      if ((image_info->scene + image_info->number_scenes - 1) <= prcvind->scene)
        break;
    tag_value = SetImageExtent(prcvind, prcvind->columns, prcvind->rows);
    if (MagickFalse == tag_value) {
      InheritException(exception, &prcvind->exception);
      return (DestroyImageList(prcvind));
    }
    switch ((int)tmp2.data_storage_type) {
    case VFF_TYP_2_BYTE:
      needle = 2;
      break;
    case VFF_TYP_4_BYTE:
      needle = 4;
      break;
    case VFF_TYP_FLOAT:
      needle = 4;
      break;
    case VFF_TYP_DOUBLE:
      needle = 8;
      break;
    default:
      needle = 1;
      break;
    }
    if (VFF_TYP_BIT != tmp2.data_storage_type)
      total_len = (size_t)(data_size * tmp2.number_data_bands);
    else
      total_len = ((prcvind->columns + 7UL) >> 3UL) * prcvind->rows;
    first = (unsigned char *)AcquireQuantumMemory(
        MagickMax(data_size, total_len), needle * sizeof(*first));
    if ((unsigned char *)NULL == first)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ReadBlob(prcvind, needle * total_len, first);
    lsb_first = 1;
    if (*(char *)&lsb_first && ((tmp2.machine_dependency != VFF_DEP_DECORDER) &&
                                (tmp2.machine_dependency != VFF_DEP_NSORDER)))
      switch ((int)tmp2.data_storage_type) {
      case VFF_TYP_2_BYTE: {
        MSBOrderShort(first, needle * total_len);
        break;
      }
      case VFF_TYP_4_BYTE:
      case VFF_TYP_FLOAT: {
        MSBOrderLong(first, needle * total_len);
        break;
      }
      default:
        break;
      }
    ic = 0.0;
    oldval = 1.0;
    if ((VFF_TYP_1_BYTE != tmp2.data_storage_type) &&
        (VFF_MS_NONE == tmp2.number_pixels)) {
      double repeat;
      switch ((int)tmp2.data_storage_type) {
      case VFF_TYP_2_BYTE:
        value = 1.0 * ((short *)first)[0];
        break;
      case VFF_TYP_4_BYTE:
        value = 1.0 * ((int *)first)[0];
        break;
      case VFF_TYP_FLOAT:
        value = ((float *)first)[0];
        break;
      case VFF_TYP_DOUBLE:
        value = ((double *)first)[0];
        break;
      default:
        value = 1.0 * first[0];
        break;
      }
      repeat = value;
      ic = value;
      for (x0 = 0; (ssize_t)total_len > x0; x0++) {
        switch ((int)tmp2.data_storage_type) {
        case VFF_TYP_2_BYTE:
          value = 1.0 * ((short *)first)[x0];
          break;
        case VFF_TYP_4_BYTE:
          value = 1.0 * ((int *)first)[x0];
          break;
        case VFF_TYP_FLOAT:
          value = ((float *)first)[x0];
          break;
        case VFF_TYP_DOUBLE:
          value = ((double *)first)[x0];
          break;
        default:
          value = 1.0 * first[x0];
          break;
        }
        if (value > repeat)
          repeat = value;
        else if (value < ic)
          ic = value;
      }
      if ((ic == 0) && (repeat == 0))
        oldval = 0;
      else if (ic == repeat) {
        oldval = (MagickRealType)QuantumRange / ic;
        ic = 0;
      } else
        oldval = (MagickRealType)QuantumRange / (repeat - ic);
    }
    cmd = (unsigned char *)first;
    x0 = 0;
    while ((ssize_t)total_len > x0) {
      switch ((int)tmp2.data_storage_type) {
      case VFF_TYP_2_BYTE:
        value = 1.0 * ((short *)first)[x0];
        break;
      case VFF_TYP_4_BYTE:
        value = 1.0 * ((int *)first)[x0];
        break;
      case VFF_TYP_FLOAT:
        value = ((float *)first)[x0];
        break;
      case VFF_TYP_DOUBLE:
        value = ((double *)first)[x0];
        break;
      default:
        value = 1.0 * first[x0];
        break;
      }
      if (VFF_MS_NONE == tmp2.number_pixels) {
        value = (value - ic) * oldval;
        if (value > QuantumRange)
          value = QuantumRange;
        else if (value < 0)
          value = 0;
      }
      *cmd = (unsigned char)((Quantum)value);
      cmd++;
      x0++;
    }
    cmd = (unsigned char *)first;
    if (VFF_TYP_BIT == tmp2.data_storage_type) {
      if (PseudoClass != prcvind->storage_class)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      for (client = 0; (ssize_t)prcvind->rows > client; client++) {
        q = QueueAuthenticPixels(prcvind, 0, client, prcvind->columns, 1,
                                 exception);
        if (q == (PixelPacket *)NULL)
          break;
        state = GetAuthenticIndexQueue(prcvind);
        for (reg = 0; (ssize_t)(prcvind->columns - 7) > reg; reg += 8) {
          for (bit = 0; bit < 8; bit++) {
            zip = (size_t)((*cmd) & (0x01 << bit) ? 0 : 1);
            SetPixelRed(q, zip == 0 ? 0 : QuantumRange);
            SetPixelGreen(q, zip == 0 ? 0 : QuantumRange);
            SetPixelBlue(q, zip == 0 ? 0 : QuantumRange);
            if (prcvind->storage_class == PseudoClass)
              SetPixelIndex(state + reg + bit, zip);
          }
          cmd++;
        }
        if ((prcvind->columns % 8) != 0) {
          bit = 0;
          while (bit < (int)(prcvind->columns % 8)) {
            zip = (size_t)((*cmd) & (0x01 << bit) ? 0 : 1);
            SetPixelRed(q, zip == 0 ? 0 : QuantumRange);
            SetPixelGreen(q, zip == 0 ? 0 : QuantumRange);
            SetPixelBlue(q, zip == 0 ? 0 : QuantumRange);
            if (prcvind->storage_class == PseudoClass)
              SetPixelIndex(state + reg + bit, zip);
            bit++;
          }
          cmd++;
        }
        if (SyncAuthenticPixels(prcvind, exception) == MagickFalse)
          break;
        if (prcvind->previous == (Image *)NULL) {
          tag_value = SetImageProgress(prcvind, LoadImageTag,
                                       (MagickOffsetType)client, prcvind->rows);
          if (tag_value == MagickFalse)
            break;
        }
      }
    } else if (PseudoClass == prcvind->storage_class)
      for (client = 0; (ssize_t)prcvind->rows > client; client++) {
        q = QueueAuthenticPixels(prcvind, 0, client, prcvind->columns, 1,
                                 exception);
        if (q == (PixelPacket *)NULL)
          break;
        state = GetAuthenticIndexQueue(prcvind);
        reg = 0;
        while (reg < (ssize_t)prcvind->columns) {
          SetPixelIndex(state + reg, *cmd++);
          reg++;
        }
        if (SyncAuthenticPixels(prcvind, exception) == MagickFalse)
          break;
        if (prcvind->previous == (Image *)NULL) {
          tag_value = SetImageProgress(prcvind, LoadImageTag,
                                       (MagickOffsetType)client, prcvind->rows);
          if (tag_value == MagickFalse)
            break;
        }
      }
    else {
      data_size = (MagickSizeType)prcvind->columns * prcvind->rows;
      for (client = 0; client < (ssize_t)prcvind->rows; client++) {
        q = QueueAuthenticPixels(prcvind, 0, client, prcvind->columns, 1,
                                 exception);
        if (q == (PixelPacket *)NULL)
          break;
        reg = 0;
        while (reg < (ssize_t)prcvind->columns) {
          SetPixelRed(q, ScaleCharToQuantum(*cmd));
          SetPixelGreen(q, ScaleCharToQuantum(*(cmd + data_size)));
          SetPixelBlue(q, ScaleCharToQuantum(*(cmd + 2 * data_size)));
          if (prcvind->colors != 0) {
            ssize_t intf;
            intf = (ssize_t)GetPixelRed(q);
            SetPixelRed(
                q,
                prcvind
                    ->colormap[(ssize_t)ConstrainColormapIndex(prcvind, intf)]
                    .runes);
            intf = (ssize_t)GetPixelGreen(q);
            SetPixelGreen(
                q,
                prcvind
                    ->colormap[(ssize_t)ConstrainColormapIndex(prcvind, intf)]
                    .green);
            intf = (ssize_t)GetPixelRed(q);
            SetPixelBlue(
                q,
                prcvind
                    ->colormap[(ssize_t)ConstrainColormapIndex(prcvind, intf)]
                    .bytes);
          }
          SetPixelOpacity(
              q, prcvind->matte != MagickFalse
                     ? QuantumRange - ScaleCharToQuantum(*(cmd + data_size * 3))
                     : OpaqueOpacity);
          cmd++;
          q++;
          reg++;
        }
        if (SyncAuthenticPixels(prcvind, exception) == MagickFalse)
          break;
        if (prcvind->previous == (Image *)NULL) {
          tag_value = SetImageProgress(prcvind, LoadImageTag,
                                       (MagickOffsetType)client, prcvind->rows);
          if (tag_value == MagickFalse)
            break;
        }
      }
    }
    first = (unsigned char *)RelinquishMagickMemory(first);
    if (PseudoClass == prcvind->storage_class)
      (void)SyncImage(prcvind);
    if (MagickFalse != EOFBlob(prcvind)) {
      ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                         prcvind->filename);
      break;
    }
    if (0 != image_info->number_scenes)
      if ((image_info->scene + image_info->number_scenes - 1) <= prcvind->scene)
        break;
    count = ReadBlob(prcvind, 1, &tmp2.identifier);
    if ((0 != count) && (0xab == tmp2.identifier)) {
      AcquireNextImage(image_info, prcvind);
      if ((Image *)NULL == GetNextImageInList(prcvind)) {
        prcvind = DestroyImageList(prcvind);
        return ((Image *)NULL);
      }
      prcvind = SyncNextImageInList(prcvind);
      tag_value = SetImageProgress(prcvind, LoadImagesTag, TellBlob(prcvind),
                                   GetBlobSize(prcvind));
      if (MagickFalse == tag_value)
        break;
    }
  } while ((0 != count) && (0xab == tmp2.identifier));
  (void)CloseBlob(prcvind);
  return (GetFirstImageInList(prcvind));
}