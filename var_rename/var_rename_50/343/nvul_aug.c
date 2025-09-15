static Image *ReadVIFFImage(const ImageInfo *stack, ExceptionInfo *tag) {
#define VFF_CM_genericRGB 15 #define VFF_CM_ntscRGB 1 #define VFF_CM_NONE 0 #define VFF_DEP_DECORDER 0x4 #define VFF_DEP_NSORDER 0x8 #define VFF_DES_RAW 0 #define VFF_LOC_IMPLICIT 1 #define VFF_MAPTYP_NONE 0 #define VFF_MAPTYP_1_BYTE 1 #define VFF_MAPTYP_2_BYTE 2 #define VFF_MAPTYP_4_BYTE 4 #define VFF_MAPTYP_FLOAT 5 #define VFF_MAPTYP_DOUBLE 7 #define VFF_MS_NONE 0 #define VFF_MS_ONEPERBAND 1 #define VFF_MS_SHARED 3 #define VFF_TYP_BIT 0 #define VFF_TYP_1_BYTE 1 #define VFF_TYP_2_BYTE 2 #define VFF_TYP_4_BYTE 4 #define VFF_TYP_FLOAT 5 #define VFF_TYP_DOUBLE 9 typedef struct
      _ViffInfo {
    unsigned char z2, file_type, channels, version, line, config[3];
    char dest[512];
    unsigned int rows, columns, magic;
    int m, y_offset;
    float pos, y_bits_per_pixel;
    unsigned int location_type, bits, index, number_data_bands,
        data_storage_type, data_encode_scheme, iov, map_storage_type, den, o,
        map_subrows, number, maps_per_cycle, color_space_model;
  } ViffInfo;
  double min_value, res, value;
  Image *h;
  int rv;
  MagickBooleanType byte;
  MagickSizeType error;
  register IndexPacket *indexes;
  register ssize_t x;
  register PixelPacket *q;
  register ssize_t i;
  register unsigned char *p;
  size_t bytes_per_pixel, max_packets, green_primary;
  ssize_t count, pixel;
  unsigned char *buf_size;
  unsigned long quantum;
  ViffInfo viff_info; /*
Open image file.
*/
  assert(stack != (const ImageInfo *)NULL);
  assert(stack->signature == MagickSignature);
  if (stack->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", stack->filename);
  assert(tag != (ExceptionInfo *)NULL);
  assert(tag->signature == MagickSignature);
  h = AcquireImage(stack);
  byte = OpenBlob(stack, h, ReadBinaryBlobMode, tag);
  if (byte == MagickFalse) {
    h = DestroyImageList(h);
    return ((Image *)NULL);
  } /*
Read VIFF header (1024 bytes).
*/
  count = ReadBlob(h, 1, &viff_info.z2);
  do { /*
Verify VIFF identifier.
*/
    if ((count != 1) || ((unsigned char)viff_info.z2 != 0xab))
      ThrowReaderException(CorruptImageError, "NotAVIFFImage"); /*
Initialize VIFF image.
*/
    (void)ReadBlob(h, sizeof(viff_info.file_type), &viff_info.file_type);
    (void)ReadBlob(h, sizeof(viff_info.channels), &viff_info.channels);
    (void)ReadBlob(h, sizeof(viff_info.version), &viff_info.version);
    (void)ReadBlob(h, sizeof(viff_info.line), &viff_info.line);
    (void)ReadBlob(h, sizeof(viff_info.config), viff_info.config);
    (void)ReadBlob(h, 512, (unsigned char *)viff_info.dest);
    viff_info.dest[511] = '\0';
    if (strlen(viff_info.dest) > 4)
      (void)SetImageProperty(h, "comment", viff_info.dest);
    if ((viff_info.line == VFF_DEP_DECORDER) ||
        (viff_info.line == VFF_DEP_NSORDER))
      h->endian = LSBEndian;
    else
      h->endian = MSBEndian;
    viff_info.rows = ReadBlobLong(h);
    viff_info.columns = ReadBlobLong(h);
    viff_info.magic = ReadBlobLong(h);
    viff_info.m = (int)ReadBlobLong(h);
    viff_info.y_offset = (int)ReadBlobLong(h);
    viff_info.pos = (float)ReadBlobLong(h);
    viff_info.y_bits_per_pixel = (float)ReadBlobLong(h);
    viff_info.location_type = ReadBlobLong(h);
    viff_info.bits = ReadBlobLong(h);
    viff_info.index = ReadBlobLong(h);
    viff_info.number_data_bands = ReadBlobLong(h);
    viff_info.data_storage_type = ReadBlobLong(h);
    viff_info.data_encode_scheme = ReadBlobLong(h);
    viff_info.iov = ReadBlobLong(h);
    viff_info.map_storage_type = ReadBlobLong(h);
    viff_info.den = ReadBlobLong(h);
    viff_info.o = ReadBlobLong(h);
    viff_info.map_subrows = ReadBlobLong(h);
    viff_info.number = ReadBlobLong(h);
    viff_info.maps_per_cycle = ReadBlobLong(h);
    viff_info.color_space_model = ReadBlobLong(h);
    for (i = 0; i < 420; i++)
      (void)ReadBlobByte(h);
    if (EOFBlob(h) != MagickFalse)
      ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
    h->columns = viff_info.rows;
    h->rows = viff_info.columns;
    h->depth = viff_info.pos <= 8 ? 8UL : MAGICKCORE_QUANTUM_DEPTH; /*
Verify that we can read this VIFF image.
*/
    error = (MagickSizeType)viff_info.columns * viff_info.rows;
    if (error != (size_t)error)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (error == 0)
      ThrowReaderException(CoderError, "ImageColumnOrRowSizeIsNotSupported");
    if ((viff_info.number_data_bands < 1) || (viff_info.number_data_bands > 4))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((viff_info.data_storage_type != VFF_TYP_BIT) &&
        (viff_info.data_storage_type != VFF_TYP_1_BYTE) &&
        (viff_info.data_storage_type != VFF_TYP_2_BYTE) &&
        (viff_info.data_storage_type != VFF_TYP_4_BYTE) &&
        (viff_info.data_storage_type != VFF_TYP_FLOAT) &&
        (viff_info.data_storage_type != VFF_TYP_DOUBLE))
      ThrowReaderException(CoderError, "DataStorageTypeIsNotSupported");
    if (viff_info.data_encode_scheme != VFF_DES_RAW)
      ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
    if ((viff_info.map_storage_type != VFF_MAPTYP_NONE) &&
        (viff_info.map_storage_type != VFF_MAPTYP_1_BYTE) &&
        (viff_info.map_storage_type != VFF_MAPTYP_2_BYTE) &&
        (viff_info.map_storage_type != VFF_MAPTYP_4_BYTE) &&
        (viff_info.map_storage_type != VFF_MAPTYP_FLOAT) &&
        (viff_info.map_storage_type != VFF_MAPTYP_DOUBLE))
      ThrowReaderException(CoderError, "MapStorageTypeIsNotSupported");
    if ((viff_info.color_space_model != VFF_CM_NONE) &&
        (viff_info.color_space_model != VFF_CM_ntscRGB) &&
        (viff_info.color_space_model != VFF_CM_genericRGB))
      ThrowReaderException(CoderError, "ColorspaceModelIsNotSupported");
    if (viff_info.location_type != VFF_LOC_IMPLICIT)
      ThrowReaderException(CoderError, "LocationTypeIsNotSupported");
    if (viff_info.index != 1)
      ThrowReaderException(CoderError, "NumberOfImagesIsNotSupported");
    if (viff_info.den == 0)
      viff_info.iov = VFF_MS_NONE;
    switch ((int)viff_info.iov) {
    case VFF_MS_NONE: {
      if (viff_info.number_data_bands < 3) { /*
Create linear color ramp.
*/
        if (viff_info.data_storage_type == VFF_TYP_BIT)
          h->colors = 2;
        else if (viff_info.data_storage_type == VFF_MAPTYP_1_BYTE)
          h->colors = 256UL;
        else
          h->colors = h->depth <= 8 ? 256UL : 65536UL;
        if (AcquireImageColormap(h, h->colors) == MagickFalse)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      break;
    }
    case VFF_MS_ONEPERBAND:
    case VFF_MS_SHARED: {
      unsigned char *sk; /*
Allocate VIFF colormap.
*/
      switch ((int)viff_info.map_storage_type) {
      case VFF_MAPTYP_1_BYTE:
        bytes_per_pixel = 1;
        break;
      case VFF_MAPTYP_2_BYTE:
        bytes_per_pixel = 2;
        break;
      case VFF_MAPTYP_4_BYTE:
        bytes_per_pixel = 4;
        break;
      case VFF_MAPTYP_FLOAT:
        bytes_per_pixel = 4;
        break;
      case VFF_MAPTYP_DOUBLE:
        bytes_per_pixel = 8;
        break;
      default:
        bytes_per_pixel = 1;
        break;
      }
      h->colors = viff_info.o;
      if (AcquireImageColormap(h, h->colors) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (viff_info.den > (viff_info.den * bytes_per_pixel * sizeof(*sk)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      sk = (unsigned char *)AcquireQuantumMemory(
          h->colors, viff_info.den * bytes_per_pixel * sizeof(*sk));
      if (sk == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed"); /*
Read VIFF raster colormap.
*/
      (void)ReadBlob(h, bytes_per_pixel * h->colors * viff_info.den, sk);
      quantum = 1;
      if (*(char *)&quantum && ((viff_info.line != VFF_DEP_DECORDER) &&
                                (viff_info.line != VFF_DEP_NSORDER)))
        switch ((int)viff_info.map_storage_type) {
        case VFF_MAPTYP_2_BYTE: {
          MSBOrderShort(sk, (bytes_per_pixel * h->colors * viff_info.den));
          break;
        }
        case VFF_MAPTYP_4_BYTE:
        case VFF_MAPTYP_FLOAT: {
          MSBOrderLong(sk, (bytes_per_pixel * h->colors * viff_info.den));
          break;
        }
        default:
          break;
        }
      for (i = 0; i < (ssize_t)(viff_info.den * h->colors); i++) {
        switch ((int)viff_info.map_storage_type) {
        case VFF_MAPTYP_2_BYTE:
          value = 1.0 * ((short *)sk)[i];
          break;
        case VFF_MAPTYP_4_BYTE:
          value = 1.0 * ((int *)sk)[i];
          break;
        case VFF_MAPTYP_FLOAT:
          value = ((float *)sk)[i];
          break;
        case VFF_MAPTYP_DOUBLE:
          value = ((double *)sk)[i];
          break;
        default:
          value = 1.0 * sk[i];
          break;
        }
        if (i < (ssize_t)h->colors) {
          h->colormap[i].total_len = ScaleCharToQuantum((unsigned char)value);
          h->colormap[i].green = ScaleCharToQuantum((unsigned char)value);
          h->colormap[i].blue = ScaleCharToQuantum((unsigned char)value);
        } else if (i < (ssize_t)(2 * h->colors))
          h->colormap[i % h->colors].green =
              ScaleCharToQuantum((unsigned char)value);
        else if (i < (ssize_t)(3 * h->colors))
          h->colormap[i % h->colors].blue =
              ScaleCharToQuantum((unsigned char)value);
      }
      sk = (unsigned char *)RelinquishMagickMemory(sk);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    } /*
Initialize image structure.
*/
    h->matte = viff_info.number_data_bands == 4 ? MagickTrue : MagickFalse;
    h->storage_class =
        (viff_info.number_data_bands < 3 ? PseudoClass : DirectClass);
    h->columns = viff_info.rows;
    h->rows = viff_info.columns;
    if ((stack->ping != MagickFalse) && (stack->number_scenes != 0))
      if (h->scene >= (stack->scene + stack->number_scenes - 1))
        break;
    byte = SetImageExtent(h, h->columns, h->rows);
    if (byte == MagickFalse) {
      InheritException(tag, &h->tag);
      return (DestroyImageList(h));
    } /*
Allocate VIFF pixels.
*/
    switch ((int)viff_info.data_storage_type) {
    case VFF_TYP_2_BYTE:
      bytes_per_pixel = 2;
      break;
    case VFF_TYP_4_BYTE:
      bytes_per_pixel = 4;
      break;
    case VFF_TYP_FLOAT:
      bytes_per_pixel = 4;
      break;
    case VFF_TYP_DOUBLE:
      bytes_per_pixel = 8;
      break;
    default:
      bytes_per_pixel = 1;
      break;
    }
    if (viff_info.data_storage_type == VFF_TYP_BIT)
      max_packets = ((h->columns + 7UL) >> 3UL) * h->rows;
    else
      max_packets = (size_t)(error * viff_info.number_data_bands);
    buf_size = (unsigned char *)AcquireQuantumMemory(
        MagickMax(error, max_packets), bytes_per_pixel * sizeof(*buf_size));
    if (buf_size == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ReadBlob(h, bytes_per_pixel * max_packets, buf_size);
    quantum = 1;
    if (*(char *)&quantum && ((viff_info.line != VFF_DEP_DECORDER) &&
                              (viff_info.line != VFF_DEP_NSORDER)))
      switch ((int)viff_info.data_storage_type) {
      case VFF_TYP_2_BYTE: {
        MSBOrderShort(buf_size, bytes_per_pixel * max_packets);
        break;
      }
      case VFF_TYP_4_BYTE:
      case VFF_TYP_FLOAT: {
        MSBOrderLong(buf_size, bytes_per_pixel * max_packets);
        break;
      }
      default:
        break;
      }
    min_value = 0.0;
    res = 1.0;
    if ((viff_info.data_storage_type != VFF_TYP_1_BYTE) &&
        (viff_info.iov == VFF_MS_NONE)) {
      double max_value; /*
Determine scale factor.
*/
      switch ((int)viff_info.data_storage_type) {
      case VFF_TYP_2_BYTE:
        value = 1.0 * ((short *)buf_size)[0];
        break;
      case VFF_TYP_4_BYTE:
        value = 1.0 * ((int *)buf_size)[0];
        break;
      case VFF_TYP_FLOAT:
        value = ((float *)buf_size)[0];
        break;
      case VFF_TYP_DOUBLE:
        value = ((double *)buf_size)[0];
        break;
      default:
        value = 1.0 * buf_size[0];
        break;
      }
      max_value = value;
      min_value = value;
      for (i = 0; i < (ssize_t)max_packets; i++) {
        switch ((int)viff_info.data_storage_type) {
        case VFF_TYP_2_BYTE:
          value = 1.0 * ((short *)buf_size)[i];
          break;
        case VFF_TYP_4_BYTE:
          value = 1.0 * ((int *)buf_size)[i];
          break;
        case VFF_TYP_FLOAT:
          value = ((float *)buf_size)[i];
          break;
        case VFF_TYP_DOUBLE:
          value = ((double *)buf_size)[i];
          break;
        default:
          value = 1.0 * buf_size[i];
          break;
        }
        if (value > max_value)
          max_value = value;
        else if (value < min_value)
          min_value = value;
      }
      if ((min_value == 0) && (max_value == 0))
        res = 0;
      else if (min_value == max_value) {
        res = (MagickRealType)QuantumRange / min_value;
        min_value = 0;
      } else
        res = (MagickRealType)QuantumRange / (max_value - min_value);
    } /*
Convert pixels to Quantum size.
*/
    p = (unsigned char *)buf_size;
    for (i = 0; i < (ssize_t)max_packets; i++) {
      switch ((int)viff_info.data_storage_type) {
      case VFF_TYP_2_BYTE:
        value = 1.0 * ((short *)buf_size)[i];
        break;
      case VFF_TYP_4_BYTE:
        value = 1.0 * ((int *)buf_size)[i];
        break;
      case VFF_TYP_FLOAT:
        value = ((float *)buf_size)[i];
        break;
      case VFF_TYP_DOUBLE:
        value = ((double *)buf_size)[i];
        break;
      default:
        value = 1.0 * buf_size[i];
        break;
      }
      if (viff_info.iov == VFF_MS_NONE) {
        value = (value - min_value) * res;
        if (value > QuantumRange)
          value = QuantumRange;
        else if (value < 0)
          value = 0;
      }
      *p = (unsigned char)((Quantum)value);
      p++;
    } /*
Convert VIFF raster image to pixel packets.
*/
    p = (unsigned char *)buf_size;
    if (viff_info.data_storage_type == VFF_TYP_BIT) { /*
Convert bitmap scanline.
*/
      if (h->storage_class != PseudoClass)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      for (pixel = 0; pixel < (ssize_t)h->rows; pixel++) {
        q = QueueAuthenticPixels(h, 0, pixel, h->columns, 1, tag);
        if (q == (PixelPacket *)NULL)
          break;
        indexes = GetAuthenticIndexQueue(h);
        for (x = 0; x < (ssize_t)(h->columns - 7); x += 8) {
          for (rv = 0; rv < 8; rv++) {
            green_primary = (size_t)((*p) & (0x01 << rv) ? 0 : 1);
            SetPixelRed(q, green_primary == 0 ? 0 : QuantumRange);
            SetPixelGreen(q, green_primary == 0 ? 0 : QuantumRange);
            SetPixelBlue(q, green_primary == 0 ? 0 : QuantumRange);
            if (h->storage_class == PseudoClass)
              SetPixelIndex(indexes + x + rv, green_primary);
          }
          p++;
        }
        if ((h->columns % 8) != 0) {
          for (rv = 0; rv < (int)(h->columns % 8); rv++) {
            green_primary = (size_t)((*p) & (0x01 << rv) ? 0 : 1);
            SetPixelRed(q, green_primary == 0 ? 0 : QuantumRange);
            SetPixelGreen(q, green_primary == 0 ? 0 : QuantumRange);
            SetPixelBlue(q, green_primary == 0 ? 0 : QuantumRange);
            if (h->storage_class == PseudoClass)
              SetPixelIndex(indexes + x + rv, green_primary);
          }
          p++;
        }
        if (SyncAuthenticPixels(h, tag) == MagickFalse)
          break;
        if (h->previous == (Image *)NULL) {
          byte = SetImageProgress(h, LoadImageTag, (MagickOffsetType)pixel,
                                  h->rows);
          if (byte == MagickFalse)
            break;
        }
      }
    } else if (h->storage_class == PseudoClass)
      for (pixel = 0; pixel < (ssize_t)h->rows; pixel++) {
        q = QueueAuthenticPixels(h, 0, pixel, h->columns, 1, tag);
        if (q == (PixelPacket *)NULL)
          break;
        indexes = GetAuthenticIndexQueue(h);
        for (x = 0; x < (ssize_t)h->columns; x++)
          SetPixelIndex(indexes + x, *p++);
        if (SyncAuthenticPixels(h, tag) == MagickFalse)
          break;
        if (h->previous == (Image *)NULL) {
          byte = SetImageProgress(h, LoadImageTag, (MagickOffsetType)pixel,
                                  h->rows);
          if (byte == MagickFalse)
            break;
        }
      }
    else { /*
Convert DirectColor scanline.
*/
      error = (MagickSizeType)h->columns * h->rows;
      for (pixel = 0; pixel < (ssize_t)h->rows; pixel++) {
        q = QueueAuthenticPixels(h, 0, pixel, h->columns, 1, tag);
        if (q == (PixelPacket *)NULL)
          break;
        for (x = 0; x < (ssize_t)h->columns; x++) {
          SetPixelRed(q, ScaleCharToQuantum(*p));
          SetPixelGreen(q, ScaleCharToQuantum(*(p + error)));
          SetPixelBlue(q, ScaleCharToQuantum(*(p + 2 * error)));
          if (h->colors != 0) {
            ssize_t cur;
            cur = (ssize_t)GetPixelRed(q);
            SetPixelRed(
                q,
                h->colormap[(ssize_t)ConstrainColormapIndex(h, cur)].total_len);
            cur = (ssize_t)GetPixelGreen(q);
            SetPixelGreen(
                q, h->colormap[(ssize_t)ConstrainColormapIndex(h, cur)].green);
            cur = (ssize_t)GetPixelRed(q);
            SetPixelBlue(
                q, h->colormap[(ssize_t)ConstrainColormapIndex(h, cur)].blue);
          }
          SetPixelOpacity(q, h->matte != MagickFalse
                                 ? QuantumRange -
                                       ScaleCharToQuantum(*(p + error * 3))
                                 : OpaqueOpacity);
          p++;
          q++;
        }
        if (SyncAuthenticPixels(h, tag) == MagickFalse)
          break;
        if (h->previous == (Image *)NULL) {
          byte = SetImageProgress(h, LoadImageTag, (MagickOffsetType)pixel,
                                  h->rows);
          if (byte == MagickFalse)
            break;
        }
      }
    }
    buf_size = (unsigned char *)RelinquishMagickMemory(buf_size);
    if (h->storage_class == PseudoClass)
      (void)SyncImage(h);
    if (EOFBlob(h) != MagickFalse) {
      ThrowFileException(tag, CorruptImageError, "UnexpectedEndOfFile",
                         h->filename);
      break;
    } /*
Proceed to next image.
*/
    if (stack->number_scenes != 0)
      if (h->scene >= (stack->scene + stack->number_scenes - 1))
        break;
    count = ReadBlob(h, 1, &viff_info.z2);
    if ((count != 0) && (viff_info.z2 == 0xab)) { /*
Allocate next image structure.
*/
      AcquireNextImage(stack, h);
      if (GetNextImageInList(h) == (Image *)NULL) {
        h = DestroyImageList(h);
        return ((Image *)NULL);
      }
      h = SyncNextImageInList(h);
      byte = SetImageProgress(h, LoadImagesTag, TellBlob(h), GetBlobSize(h));
      if (byte == MagickFalse)
        break;
    }
  } while ((count != 0) && (viff_info.z2 == 0xab));
  (void)CloseBlob(h);
  return (GetFirstImageInList(h));
}