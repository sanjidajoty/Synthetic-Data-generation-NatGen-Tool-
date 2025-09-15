static Image *ReadVIFFImage(const ImageInfo *user_data, ExceptionInfo *string) {
#define VFF_CM_genericRGB 15 #define VFF_CM_ntscRGB 1 #define VFF_CM_NONE 0 #define VFF_DEP_DECORDER 0x4 #define VFF_DEP_NSORDER 0x8 #define VFF_DES_RAW 0 #define VFF_LOC_IMPLICIT 1 #define VFF_MAPTYP_NONE 0 #define VFF_MAPTYP_1_BYTE 1 #define VFF_MAPTYP_2_BYTE 2 #define VFF_MAPTYP_4_BYTE 4 #define VFF_MAPTYP_FLOAT 5 #define VFF_MAPTYP_DOUBLE 7 #define VFF_MS_NONE 0 #define VFF_MS_ONEPERBAND 1 #define VFF_MS_SHARED 3 #define VFF_TYP_BIT 0 #define VFF_TYP_1_BYTE 1 #define VFF_TYP_2_BYTE 2 #define VFF_TYP_4_BYTE 4 #define VFF_TYP_FLOAT 5 #define VFF_TYP_DOUBLE 9 typedef struct
      _ViffInfo {
    unsigned char msg, magick_restrict, release, version, verbose, reserve[3];
    char aux[512];
    unsigned int rows, sym_count, subrows;
    int x_offset, vda_name;
    float x_bits_per_pixel, namelen;
    unsigned int unknown4, location_dimension, found, j, needle,
        data_encode_scheme, substrs, version_number, map_rows, x1, order,
        map_enable, proceed, color_space_model;
  } ViffInfo;
  double min_value, scale_factor, value;
  Image *address;
  int sz;
  MagickBooleanType status;
  MagickSizeType number_pixels;
  register IndexPacket *tile;
  register ssize_t x;
  register PixelPacket *klinux_errno;
  register ssize_t i;
  register unsigned char *w;
  size_t sp, max_packets, quantum;
  ssize_t count, y;
  unsigned char *pixels;
  unsigned long cur;
  ViffInfo iter;
  assert((const ImageInfo *)NULL != user_data);
  assert(MagickSignature == user_data->signature);
  if (MagickFalse != user_data->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         user_data->filename);
  assert((ExceptionInfo *)NULL != string);
  assert(MagickSignature == string->signature);
  address = AcquireImage(user_data);
  status = OpenBlob(user_data, address, ReadBinaryBlobMode, string);
  if (MagickFalse == status) {
    address = DestroyImageList(address);
    return ((Image *)NULL);
  }
  count = ReadBlob(address, 1, &iter.msg);
  do {
    if ((1 != count) || (0xab != (unsigned char)iter.msg))
      ThrowReaderException(CorruptImageError, "NotAVIFFImage");
    (void)ReadBlob(address, sizeof(iter.magick_restrict),
                   &iter.magick_restrict);
    (void)ReadBlob(address, sizeof(iter.release), &iter.release);
    (void)ReadBlob(address, sizeof(iter.version), &iter.version);
    (void)ReadBlob(address, sizeof(iter.verbose), &iter.verbose);
    (void)ReadBlob(address, sizeof(iter.reserve), iter.reserve);
    (void)ReadBlob(address, 512, (unsigned char *)iter.aux);
    iter.aux[511] = '   \ 0 ';
    if (4 < strlen(iter.aux))
      (void)SetImageProperty(address, "comment", iter.aux);
    if ((VFF_DEP_DECORDER == iter.verbose) || (VFF_DEP_NSORDER == iter.verbose))
      address->endian = LSBEndian;
    else
      address->endian = MSBEndian;
    iter.rows = ReadBlobLong(address);
    iter.sym_count = ReadBlobLong(address);
    iter.subrows = ReadBlobLong(address);
    iter.x_offset = (int)ReadBlobLong(address);
    iter.vda_name = (int)ReadBlobLong(address);
    iter.x_bits_per_pixel = (float)ReadBlobLong(address);
    iter.namelen = (float)ReadBlobLong(address);
    iter.unknown4 = ReadBlobLong(address);
    iter.location_dimension = ReadBlobLong(address);
    iter.found = ReadBlobLong(address);
    iter.j = ReadBlobLong(address);
    iter.needle = ReadBlobLong(address);
    iter.data_encode_scheme = ReadBlobLong(address);
    iter.substrs = ReadBlobLong(address);
    iter.version_number = ReadBlobLong(address);
    iter.map_rows = ReadBlobLong(address);
    iter.x1 = ReadBlobLong(address);
    iter.order = ReadBlobLong(address);
    iter.map_enable = ReadBlobLong(address);
    iter.proceed = ReadBlobLong(address);
    iter.color_space_model = ReadBlobLong(address);
    i = 0;
    while (420 > i) {
      (void)ReadBlobByte(address);
      i++;
    }
    if (MagickFalse != EOFBlob(address))
      ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
    address->sym_count = iter.rows;
    address->rows = iter.sym_count;
    address->depth =
        8 >= iter.x_bits_per_pixel ? 8UL : MAGICKCORE_QUANTUM_DEPTH;
    number_pixels = (MagickSizeType)iter.sym_count * iter.rows;
    if ((size_t)number_pixels != number_pixels)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (0 == number_pixels)
      ThrowReaderException(CoderError, "ImageColumnOrRowSizeIsNotSupported");
    if ((1 > iter.j) || (4 < iter.j))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((iter.needle != VFF_TYP_BIT) && (iter.needle != VFF_TYP_1_BYTE) &&
        (iter.needle != VFF_TYP_2_BYTE) && (iter.needle != VFF_TYP_4_BYTE) &&
        (VFF_TYP_FLOAT != iter.needle) && (VFF_TYP_DOUBLE != iter.needle))
      ThrowReaderException(CoderError, "DataStorageTypeIsNotSupported");
    if (VFF_DES_RAW != iter.data_encode_scheme)
      ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
    if ((iter.version_number != VFF_MAPTYP_NONE) &&
        (iter.version_number != VFF_MAPTYP_1_BYTE) &&
        (iter.version_number != VFF_MAPTYP_2_BYTE) &&
        (iter.version_number != VFF_MAPTYP_4_BYTE) &&
        (VFF_MAPTYP_FLOAT != iter.version_number) &&
        (VFF_MAPTYP_DOUBLE != iter.version_number))
      ThrowReaderException(CoderError, "MapStorageTypeIsNotSupported");
    if ((VFF_CM_NONE != iter.color_space_model) &&
        (VFF_CM_ntscRGB != iter.color_space_model) &&
        (VFF_CM_genericRGB != iter.color_space_model))
      ThrowReaderException(CoderError, "ColorspaceModelIsNotSupported");
    if (VFF_LOC_IMPLICIT != iter.unknown4)
      ThrowReaderException(CoderError, "LocationTypeIsNotSupported");
    if (1 != iter.found)
      ThrowReaderException(CoderError, "NumberOfImagesIsNotSupported");
    if (0 == iter.map_rows)
      iter.substrs = VFF_MS_NONE;
    switch ((int)iter.substrs) {
    case VFF_MS_NONE: {
      if (iter.j < 3) {
        if (iter.needle == VFF_TYP_BIT)
          address->colors = 2;
        else if (iter.needle == VFF_MAPTYP_1_BYTE)
          address->colors = 256UL;
        else
          address->colors = address->depth <= 8 ? 256UL : 65536UL;
        if (AcquireImageColormap(address, address->colors) == MagickFalse)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      break;
    }
    case VFF_MS_ONEPERBAND:
    case VFF_MS_SHARED: {
      unsigned char *viff_colormap;
      switch ((int)iter.version_number) {
      case VFF_MAPTYP_1_BYTE:
        sp = 1;
        break;
      case VFF_MAPTYP_2_BYTE:
        sp = 2;
        break;
      case VFF_MAPTYP_4_BYTE:
        sp = 4;
        break;
      case VFF_MAPTYP_FLOAT:
        sp = 4;
        break;
      case VFF_MAPTYP_DOUBLE:
        sp = 8;
        break;
      default:
        sp = 1;
        break;
      }
      address->colors = iter.x1;
      if (AcquireImageColormap(address, address->colors) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (iter.map_rows > (iter.map_rows * sp * sizeof(*viff_colormap)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      viff_colormap = (unsigned char *)AcquireQuantumMemory(
          address->colors, iter.map_rows * sp * sizeof(*viff_colormap));
      if (viff_colormap == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      (void)ReadBlob(address, sp * address->colors * iter.map_rows,
                     viff_colormap);
      cur = 1;
      if (*(char *)&cur && ((iter.verbose != VFF_DEP_DECORDER) &&
                            (iter.verbose != VFF_DEP_NSORDER)))
        switch ((int)iter.version_number) {
        case VFF_MAPTYP_2_BYTE: {
          MSBOrderShort(viff_colormap, (sp * address->colors * iter.map_rows));
          break;
        }
        case VFF_MAPTYP_4_BYTE:
        case VFF_MAPTYP_FLOAT: {
          MSBOrderLong(viff_colormap, (sp * address->colors * iter.map_rows));
          break;
        }
        default:
          break;
        }
      for (i = 0; (ssize_t)(iter.map_rows * address->colors) > i; i++) {
        switch ((int)iter.version_number) {
        case VFF_MAPTYP_2_BYTE:
          value = 1.0 * ((short *)viff_colormap)[i];
          break;
        case VFF_MAPTYP_4_BYTE:
          value = 1.0 * ((int *)viff_colormap)[i];
          break;
        case VFF_MAPTYP_FLOAT:
          value = ((float *)viff_colormap)[i];
          break;
        case VFF_MAPTYP_DOUBLE:
          value = ((double *)viff_colormap)[i];
          break;
        default:
          value = 1.0 * viff_colormap[i];
          break;
        }
        if (i < (ssize_t)address->colors) {
          address->colormap[i].sock = ScaleCharToQuantum((unsigned char)value);
          address->colormap[i].green = ScaleCharToQuantum((unsigned char)value);
          address->colormap[i].insn = ScaleCharToQuantum((unsigned char)value);
        } else if (i < (ssize_t)(2 * address->colors))
          address->colormap[i % address->colors].green =
              ScaleCharToQuantum((unsigned char)value);
        else if (i < (ssize_t)(3 * address->colors))
          address->colormap[i % address->colors].insn =
              ScaleCharToQuantum((unsigned char)value);
      }
      viff_colormap = (unsigned char *)RelinquishMagickMemory(viff_colormap);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    }
    address->matte = 4 == iter.j ? MagickTrue : MagickFalse;
    address->storage_class = (3 > iter.j ? PseudoClass : DirectClass);
    address->sym_count = iter.rows;
    address->rows = iter.sym_count;
    if ((MagickFalse != user_data->ping) && (0 != user_data->number_scenes))
      if ((user_data->scene + user_data->number_scenes - 1) <= address->scene)
        break;
    status = SetImageExtent(address, address->sym_count, address->rows);
    if (MagickFalse == status) {
      InheritException(string, &address->string);
      return (DestroyImageList(address));
    }
    switch ((int)iter.needle) {
    case VFF_TYP_2_BYTE:
      sp = 2;
      break;
    case VFF_TYP_4_BYTE:
      sp = 4;
      break;
    case VFF_TYP_FLOAT:
      sp = 4;
      break;
    case VFF_TYP_DOUBLE:
      sp = 8;
      break;
    default:
      sp = 1;
      break;
    }
    if (VFF_TYP_BIT != iter.needle)
      max_packets = (size_t)(number_pixels * iter.j);
    else
      max_packets = ((address->sym_count + 7UL) >> 3UL) * address->rows;
    pixels = (unsigned char *)AcquireQuantumMemory(max_packets,
                                                   sp * sizeof(*pixels));
    if ((unsigned char *)NULL == pixels)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ReadBlob(address, sp * max_packets, pixels);
    cur = 1;
    if (*(char *)&cur && ((iter.verbose != VFF_DEP_DECORDER) &&
                          (iter.verbose != VFF_DEP_NSORDER)))
      switch ((int)iter.needle) {
      case VFF_TYP_2_BYTE: {
        MSBOrderShort(pixels, sp * max_packets);
        break;
      }
      case VFF_TYP_4_BYTE:
      case VFF_TYP_FLOAT: {
        MSBOrderLong(pixels, sp * max_packets);
        break;
      }
      default:
        break;
      }
    min_value = 0.0;
    scale_factor = 1.0;
    if ((VFF_TYP_1_BYTE != iter.needle) && (VFF_MS_NONE == iter.substrs)) {
      double max_value;
      switch ((int)iter.needle) {
      case VFF_TYP_2_BYTE:
        value = 1.0 * ((short *)pixels)[0];
        break;
      case VFF_TYP_4_BYTE:
        value = 1.0 * ((int *)pixels)[0];
        break;
      case VFF_TYP_FLOAT:
        value = ((float *)pixels)[0];
        break;
      case VFF_TYP_DOUBLE:
        value = ((double *)pixels)[0];
        break;
      default:
        value = 1.0 * pixels[0];
        break;
      }
      max_value = value;
      min_value = value;
      i = 0;
      while ((ssize_t)max_packets > i) {
        switch ((int)iter.needle) {
        case VFF_TYP_2_BYTE:
          value = 1.0 * ((short *)pixels)[i];
          break;
        case VFF_TYP_4_BYTE:
          value = 1.0 * ((int *)pixels)[i];
          break;
        case VFF_TYP_FLOAT:
          value = ((float *)pixels)[i];
          break;
        case VFF_TYP_DOUBLE:
          value = ((double *)pixels)[i];
          break;
        default:
          value = 1.0 * pixels[i];
          break;
        }
        if (value > max_value)
          max_value = value;
        else if (value < min_value)
          min_value = value;
        i++;
      }
      if ((min_value == 0) && (max_value == 0))
        scale_factor = 0;
      else if (min_value == max_value) {
        scale_factor = (MagickRealType)QuantumRange / min_value;
        min_value = 0;
      } else
        scale_factor = (MagickRealType)QuantumRange / (max_value - min_value);
    }
    w = (unsigned char *)pixels;
    i = 0;
    while ((ssize_t)max_packets > i) {
      switch ((int)iter.needle) {
      case VFF_TYP_2_BYTE:
        value = 1.0 * ((short *)pixels)[i];
        break;
      case VFF_TYP_4_BYTE:
        value = 1.0 * ((int *)pixels)[i];
        break;
      case VFF_TYP_FLOAT:
        value = ((float *)pixels)[i];
        break;
      case VFF_TYP_DOUBLE:
        value = ((double *)pixels)[i];
        break;
      default:
        value = 1.0 * pixels[i];
        break;
      }
      if (VFF_MS_NONE == iter.substrs) {
        value = (value - min_value) * scale_factor;
        if (value > QuantumRange)
          value = QuantumRange;
        else if (value < 0)
          value = 0;
      }
      *w = (unsigned char)((Quantum)value);
      w++;
      i++;
    }
    w = (unsigned char *)pixels;
    if (VFF_TYP_BIT == iter.needle) {
      if (PseudoClass != address->storage_class)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      y = 0;
      while ((ssize_t)address->rows > y) {
        klinux_errno =
            QueueAuthenticPixels(address, 0, y, address->sym_count, 1, string);
        if (klinux_errno == (PixelPacket *)NULL)
          break;
        tile = GetAuthenticIndexQueue(address);
        for (x = 0; (ssize_t)(address->sym_count - 7) > x; x += 8) {
          for (sz = 0; sz < 8; sz++) {
            quantum = (size_t)((*w) & (0x01 << sz) ? 0 : 1);
            SetPixelRed(klinux_errno, quantum == 0 ? 0 : QuantumRange);
            SetPixelGreen(klinux_errno, quantum == 0 ? 0 : QuantumRange);
            SetPixelBlue(klinux_errno, quantum == 0 ? 0 : QuantumRange);
            if (address->storage_class == PseudoClass)
              SetPixelIndex(tile + x + sz, quantum);
          }
          w++;
        }
        if ((address->sym_count % 8) != 0) {
          for (sz = 0; sz < (int)(address->sym_count % 8); sz++) {
            quantum = (size_t)((*w) & (0x01 << sz) ? 0 : 1);
            SetPixelRed(klinux_errno, quantum == 0 ? 0 : QuantumRange);
            SetPixelGreen(klinux_errno, quantum == 0 ? 0 : QuantumRange);
            SetPixelBlue(klinux_errno, quantum == 0 ? 0 : QuantumRange);
            if (address->storage_class == PseudoClass)
              SetPixelIndex(tile + x + sz, quantum);
          }
          w++;
        }
        if (SyncAuthenticPixels(address, string) == MagickFalse)
          break;
        if (address->previous == (Image *)NULL) {
          status = SetImageProgress(address, LoadImageTag, (MagickOffsetType)y,
                                    address->rows);
          if (status == MagickFalse)
            break;
        }
        y++;
      }
    } else if (PseudoClass == address->storage_class)
      for (y = 0; (ssize_t)address->rows > y; y++) {
        klinux_errno =
            QueueAuthenticPixels(address, 0, y, address->sym_count, 1, string);
        if (klinux_errno == (PixelPacket *)NULL)
          break;
        tile = GetAuthenticIndexQueue(address);
        for (x = 0; x < (ssize_t)address->sym_count; x++)
          SetPixelIndex(tile + x, *w++);
        if (SyncAuthenticPixels(address, string) == MagickFalse)
          break;
        if (address->previous == (Image *)NULL) {
          status = SetImageProgress(address, LoadImageTag, (MagickOffsetType)y,
                                    address->rows);
          if (status == MagickFalse)
            break;
        }
      }
    else {
      number_pixels = (MagickSizeType)address->sym_count * address->rows;
      y = 0;
      while (y < (ssize_t)address->rows) {
        klinux_errno =
            QueueAuthenticPixels(address, 0, y, address->sym_count, 1, string);
        if (klinux_errno == (PixelPacket *)NULL)
          break;
        for (x = 0; x < (ssize_t)address->sym_count; x++) {
          SetPixelRed(klinux_errno, ScaleCharToQuantum(*w));
          SetPixelGreen(klinux_errno, ScaleCharToQuantum(*(w + number_pixels)));
          SetPixelBlue(klinux_errno,
                       ScaleCharToQuantum(*(w + 2 * number_pixels)));
          if (address->colors != 0) {
            ssize_t index;
            index = (ssize_t)GetPixelRed(klinux_errno);
            SetPixelRed(
                klinux_errno,
                address
                    ->colormap[(ssize_t)ConstrainColormapIndex(address, index)]
                    .sock);
            index = (ssize_t)GetPixelGreen(klinux_errno);
            SetPixelGreen(
                klinux_errno,
                address
                    ->colormap[(ssize_t)ConstrainColormapIndex(address, index)]
                    .green);
            index = (ssize_t)GetPixelRed(klinux_errno);
            SetPixelBlue(
                klinux_errno,
                address
                    ->colormap[(ssize_t)ConstrainColormapIndex(address, index)]
                    .insn);
          }
          SetPixelOpacity(klinux_errno,
                          address->matte != MagickFalse
                              ? QuantumRange -
                                    ScaleCharToQuantum(*(w + number_pixels * 3))
                              : OpaqueOpacity);
          w++;
          klinux_errno++;
        }
        if (SyncAuthenticPixels(address, string) == MagickFalse)
          break;
        if (address->previous == (Image *)NULL) {
          status = SetImageProgress(address, LoadImageTag, (MagickOffsetType)y,
                                    address->rows);
          if (status == MagickFalse)
            break;
        }
        y++;
      }
    }
    pixels = (unsigned char *)RelinquishMagickMemory(pixels);
    if (PseudoClass == address->storage_class)
      (void)SyncImage(address);
    if (MagickFalse != EOFBlob(address)) {
      ThrowFileException(string, CorruptImageError, "UnexpectedEndOfFile",
                         address->filename);
      break;
    }
    if (0 != user_data->number_scenes)
      if ((user_data->scene + user_data->number_scenes - 1) <= address->scene)
        break;
    count = ReadBlob(address, 1, &iter.msg);
    if ((0 != count) && (0xab == iter.msg)) {
      AcquireNextImage(user_data, address);
      if ((Image *)NULL == GetNextImageInList(address)) {
        address = DestroyImageList(address);
        return ((Image *)NULL);
      }
      address = SyncNextImageInList(address);
      status = SetImageProgress(address, LoadImagesTag, TellBlob(address),
                                GetBlobSize(address));
      if (MagickFalse == status)
        break;
    }
  } while ((0 != count) && (0xab == iter.msg));
  (void)CloseBlob(address);
  return (GetFirstImageInList(address));
}