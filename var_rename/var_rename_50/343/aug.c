static Image *ReadVIFFImage(const ImageInfo *sv, ExceptionInfo *resp_buftype) {
#define VFF_CM_genericRGB 15 #define VFF_CM_ntscRGB 1 #define VFF_CM_NONE 0 #define VFF_DEP_DECORDER 0x4 #define VFF_DEP_NSORDER 0x8 #define VFF_DES_RAW 0 #define VFF_LOC_IMPLICIT 1 #define VFF_MAPTYP_NONE 0 #define VFF_MAPTYP_1_BYTE 1 #define VFF_MAPTYP_2_BYTE 2 #define VFF_MAPTYP_4_BYTE 4 #define VFF_MAPTYP_FLOAT 5 #define VFF_MAPTYP_DOUBLE 7 #define VFF_MS_NONE 0 #define VFF_MS_ONEPERBAND 1 #define VFF_MS_SHARED 3 #define VFF_TYP_BIT 0 #define VFF_TYP_1_BYTE 1 #define VFF_TYP_2_BYTE 2 #define VFF_TYP_4_BYTE 4 #define VFF_TYP_FLOAT 5 #define VFF_TYP_DOUBLE 9 typedef struct
      _ViffInfo {
    unsigned char identifier, file_type, anal, version, separate, reserve[3];
    char comment[512];
    unsigned int rows, version, sa;
    int x_offset, y_offset;
    float x_bits_per_pixel, y_bits_per_pixel;
    unsigned int xid, inode, resp, number_data_bands, data_storage_type,
        data_encode_scheme, property, sb, buf_len, map_columns, map_subrows,
        map_enable, out_len, context;
  } ViffInfo;
  double opacity, scale_factor, l;
  Image *endp;
  int bit;
  MagickBooleanType settings;
  MagickSizeType number_pixels;
  register IndexPacket *out;
  register ssize_t req;
  register PixelPacket *q;
  register ssize_t rest;
  register unsigned char *vda_name;
  size_t bytes_per_pixel, ops, quantum;
  ssize_t count, y;
  unsigned char *pixels;
  unsigned long lsb_first;
  ViffInfo repeat; /*
Open image file.
*/
  assert(sv != (const ImageInfo *)NULL);
  assert(sv->signature == MagickSignature);
  if (sv->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", sv->filename);
  assert(resp_buftype != (ExceptionInfo *)NULL);
  assert(resp_buftype->signature == MagickSignature);
  endp = AcquireImage(sv);
  settings = OpenBlob(sv, endp, ReadBinaryBlobMode, resp_buftype);
  if (settings == MagickFalse) {
    endp = DestroyImageList(endp);
    return ((Image *)NULL);
  } /*
Read VIFF header (1024 bytes).
*/
  count = ReadBlob(endp, 1, &repeat.identifier);
  do { /*
Verify VIFF identifier.
*/
    if ((count != 1) || ((unsigned char)repeat.identifier != 0xab))
      ThrowReaderException(CorruptImageError, "NotAVIFFImage"); /*
Initialize VIFF image.
*/
    (void)ReadBlob(endp, sizeof(repeat.file_type), &repeat.file_type);
    (void)ReadBlob(endp, sizeof(repeat.anal), &repeat.anal);
    (void)ReadBlob(endp, sizeof(repeat.version), &repeat.version);
    (void)ReadBlob(endp, sizeof(repeat.separate), &repeat.separate);
    (void)ReadBlob(endp, sizeof(repeat.reserve), repeat.reserve);
    (void)ReadBlob(endp, 512, (unsigned char *)repeat.comment);
    repeat.comment[511] = '\0';
    if (strlen(repeat.comment) > 4)
      (void)SetImageProperty(endp, "comment", repeat.comment);
    if ((repeat.separate == VFF_DEP_DECORDER) ||
        (repeat.separate == VFF_DEP_NSORDER))
      endp->endian = LSBEndian;
    else
      endp->endian = MSBEndian;
    repeat.rows = ReadBlobLong(endp);
    repeat.version = ReadBlobLong(endp);
    repeat.sa = ReadBlobLong(endp);
    repeat.x_offset = (int)ReadBlobLong(endp);
    repeat.y_offset = (int)ReadBlobLong(endp);
    repeat.x_bits_per_pixel = (float)ReadBlobLong(endp);
    repeat.y_bits_per_pixel = (float)ReadBlobLong(endp);
    repeat.xid = ReadBlobLong(endp);
    repeat.inode = ReadBlobLong(endp);
    repeat.resp = ReadBlobLong(endp);
    repeat.number_data_bands = ReadBlobLong(endp);
    repeat.data_storage_type = ReadBlobLong(endp);
    repeat.data_encode_scheme = ReadBlobLong(endp);
    repeat.property = ReadBlobLong(endp);
    repeat.sb = ReadBlobLong(endp);
    repeat.buf_len = ReadBlobLong(endp);
    repeat.map_columns = ReadBlobLong(endp);
    repeat.map_subrows = ReadBlobLong(endp);
    repeat.map_enable = ReadBlobLong(endp);
    repeat.out_len = ReadBlobLong(endp);
    repeat.context = ReadBlobLong(endp);
    for (rest = 0; rest < 420; rest++)
      (void)ReadBlobByte(endp);
    if (EOFBlob(endp) != MagickFalse)
      ThrowReaderException(CorruptImageError, "UnexpectedEndOfFile");
    endp->version = repeat.rows;
    endp->rows = repeat.version;
    endp->depth =
        repeat.x_bits_per_pixel <= 8 ? 8UL : MAGICKCORE_QUANTUM_DEPTH; /*
Verify that we can read this VIFF image.
*/
    number_pixels = (MagickSizeType)repeat.version * repeat.rows;
    if (number_pixels != (size_t)number_pixels)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    if (number_pixels == 0)
      ThrowReaderException(CoderError, "ImageColumnOrRowSizeIsNotSupported");
    if ((repeat.number_data_bands < 1) || (repeat.number_data_bands > 4))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    if ((repeat.data_storage_type != VFF_TYP_BIT) &&
        (repeat.data_storage_type != VFF_TYP_1_BYTE) &&
        (repeat.data_storage_type != VFF_TYP_2_BYTE) &&
        (repeat.data_storage_type != VFF_TYP_4_BYTE) &&
        (repeat.data_storage_type != VFF_TYP_FLOAT) &&
        (repeat.data_storage_type != VFF_TYP_DOUBLE))
      ThrowReaderException(CoderError, "DataStorageTypeIsNotSupported");
    if (repeat.data_encode_scheme != VFF_DES_RAW)
      ThrowReaderException(CoderError, "DataEncodingSchemeIsNotSupported");
    if ((repeat.sb != VFF_MAPTYP_NONE) && (repeat.sb != VFF_MAPTYP_1_BYTE) &&
        (repeat.sb != VFF_MAPTYP_2_BYTE) && (repeat.sb != VFF_MAPTYP_4_BYTE) &&
        (repeat.sb != VFF_MAPTYP_FLOAT) && (repeat.sb != VFF_MAPTYP_DOUBLE))
      ThrowReaderException(CoderError, "MapStorageTypeIsNotSupported");
    if ((repeat.context != VFF_CM_NONE) && (repeat.context != VFF_CM_ntscRGB) &&
        (repeat.context != VFF_CM_genericRGB))
      ThrowReaderException(CoderError, "ColorspaceModelIsNotSupported");
    if (repeat.xid != VFF_LOC_IMPLICIT)
      ThrowReaderException(CoderError, "LocationTypeIsNotSupported");
    if (repeat.resp != 1)
      ThrowReaderException(CoderError, "NumberOfImagesIsNotSupported");
    if (repeat.buf_len == 0)
      repeat.property = VFF_MS_NONE;
    switch ((int)repeat.property) {
    case VFF_MS_NONE: {
      if (repeat.number_data_bands < 3) { /*
Create linear color ramp.
*/
        if (repeat.data_storage_type == VFF_TYP_BIT)
          endp->colors = 2;
        else if (repeat.data_storage_type == VFF_MAPTYP_1_BYTE)
          endp->colors = 256UL;
        else
          endp->colors = endp->depth <= 8 ? 256UL : 65536UL;
        if (AcquireImageColormap(endp, endp->colors) == MagickFalse)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      break;
    }
    case VFF_MS_ONEPERBAND:
    case VFF_MS_SHARED: {
      unsigned char *mask; /*
Allocate VIFF colormap.
*/
      switch ((int)repeat.sb) {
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
      endp->colors = repeat.map_columns;
      if (AcquireImageColormap(endp, endp->colors) == MagickFalse)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (repeat.buf_len > (repeat.buf_len * bytes_per_pixel * sizeof(*mask)))
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      mask = (unsigned char *)AcquireQuantumMemory(
          endp->colors, repeat.buf_len * bytes_per_pixel * sizeof(*mask));
      if (mask == (unsigned char *)NULL)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed"); /*
Read VIFF raster colormap.
*/
      (void)ReadBlob(endp, bytes_per_pixel * endp->colors * repeat.buf_len,
                     mask);
      lsb_first = 1;
      if (*(char *)&lsb_first && ((repeat.separate != VFF_DEP_DECORDER) &&
                                  (repeat.separate != VFF_DEP_NSORDER)))
        switch ((int)repeat.sb) {
        case VFF_MAPTYP_2_BYTE: {
          MSBOrderShort(mask,
                        (bytes_per_pixel * endp->colors * repeat.buf_len));
          break;
        }
        case VFF_MAPTYP_4_BYTE:
        case VFF_MAPTYP_FLOAT: {
          MSBOrderLong(mask, (bytes_per_pixel * endp->colors * repeat.buf_len));
          break;
        }
        default:
          break;
        }
      for (rest = 0; rest < (ssize_t)(repeat.buf_len * endp->colors); rest++) {
        switch ((int)repeat.sb) {
        case VFF_MAPTYP_2_BYTE:
          l = 1.0 * ((short *)mask)[rest];
          break;
        case VFF_MAPTYP_4_BYTE:
          l = 1.0 * ((int *)mask)[rest];
          break;
        case VFF_MAPTYP_FLOAT:
          l = ((float *)mask)[rest];
          break;
        case VFF_MAPTYP_DOUBLE:
          l = ((double *)mask)[rest];
          break;
        default:
          l = 1.0 * mask[rest];
          break;
        }
        if (rest < (ssize_t)endp->colors) {
          endp->colormap[rest].red = ScaleCharToQuantum((unsigned char)l);
          endp->colormap[rest].ch = ScaleCharToQuantum((unsigned char)l);
          endp->colormap[rest].blue = ScaleCharToQuantum((unsigned char)l);
        } else if (rest < (ssize_t)(2 * endp->colors))
          endp->colormap[rest % endp->colors].ch =
              ScaleCharToQuantum((unsigned char)l);
        else if (rest < (ssize_t)(3 * endp->colors))
          endp->colormap[rest % endp->colors].blue =
              ScaleCharToQuantum((unsigned char)l);
      }
      mask = (unsigned char *)RelinquishMagickMemory(mask);
      break;
    }
    default:
      ThrowReaderException(CoderError, "ColormapTypeNotSupported");
    } /*
Initialize image structure.
*/
    endp->matte = repeat.number_data_bands == 4 ? MagickTrue : MagickFalse;
    endp->storage_class =
        (repeat.number_data_bands < 3 ? PseudoClass : DirectClass);
    endp->version = repeat.rows;
    endp->rows = repeat.version;
    if ((sv->ping != MagickFalse) && (sv->number_scenes != 0))
      if (endp->scene >= (sv->scene + sv->number_scenes - 1))
        break;
    settings = SetImageExtent(endp, endp->version, endp->rows);
    if (settings == MagickFalse) {
      InheritException(resp_buftype, &endp->resp_buftype);
      return (DestroyImageList(endp));
    } /*
Allocate VIFF pixels.
*/
    switch ((int)repeat.data_storage_type) {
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
    if (repeat.data_storage_type == VFF_TYP_BIT)
      ops = ((endp->version + 7UL) >> 3UL) * endp->rows;
    else
      ops = (size_t)(number_pixels * repeat.number_data_bands);
    pixels = (unsigned char *)AcquireQuantumMemory(ops, bytes_per_pixel *
                                                            sizeof(*pixels));
    if (pixels == (unsigned char *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ReadBlob(endp, bytes_per_pixel * ops, pixels);
    lsb_first = 1;
    if (*(char *)&lsb_first && ((repeat.separate != VFF_DEP_DECORDER) &&
                                (repeat.separate != VFF_DEP_NSORDER)))
      switch ((int)repeat.data_storage_type) {
      case VFF_TYP_2_BYTE: {
        MSBOrderShort(pixels, bytes_per_pixel * ops);
        break;
      }
      case VFF_TYP_4_BYTE:
      case VFF_TYP_FLOAT: {
        MSBOrderLong(pixels, bytes_per_pixel * ops);
        break;
      }
      default:
        break;
      }
    opacity = 0.0;
    scale_factor = 1.0;
    if ((repeat.data_storage_type != VFF_TYP_1_BYTE) &&
        (repeat.property == VFF_MS_NONE)) {
      double rec; /*
Determine scale factor.
*/
      switch ((int)repeat.data_storage_type) {
      case VFF_TYP_2_BYTE:
        l = 1.0 * ((short *)pixels)[0];
        break;
      case VFF_TYP_4_BYTE:
        l = 1.0 * ((int *)pixels)[0];
        break;
      case VFF_TYP_FLOAT:
        l = ((float *)pixels)[0];
        break;
      case VFF_TYP_DOUBLE:
        l = ((double *)pixels)[0];
        break;
      default:
        l = 1.0 * pixels[0];
        break;
      }
      rec = l;
      opacity = l;
      for (rest = 0; rest < (ssize_t)ops; rest++) {
        switch ((int)repeat.data_storage_type) {
        case VFF_TYP_2_BYTE:
          l = 1.0 * ((short *)pixels)[rest];
          break;
        case VFF_TYP_4_BYTE:
          l = 1.0 * ((int *)pixels)[rest];
          break;
        case VFF_TYP_FLOAT:
          l = ((float *)pixels)[rest];
          break;
        case VFF_TYP_DOUBLE:
          l = ((double *)pixels)[rest];
          break;
        default:
          l = 1.0 * pixels[rest];
          break;
        }
        if (l > rec)
          rec = l;
        else if (l < opacity)
          opacity = l;
      }
      if ((opacity == 0) && (rec == 0))
        scale_factor = 0;
      else if (opacity == rec) {
        scale_factor = (MagickRealType)QuantumRange / opacity;
        opacity = 0;
      } else
        scale_factor = (MagickRealType)QuantumRange / (rec - opacity);
    } /*
Convert pixels to Quantum size.
*/
    vda_name = (unsigned char *)pixels;
    for (rest = 0; rest < (ssize_t)ops; rest++) {
      switch ((int)repeat.data_storage_type) {
      case VFF_TYP_2_BYTE:
        l = 1.0 * ((short *)pixels)[rest];
        break;
      case VFF_TYP_4_BYTE:
        l = 1.0 * ((int *)pixels)[rest];
        break;
      case VFF_TYP_FLOAT:
        l = ((float *)pixels)[rest];
        break;
      case VFF_TYP_DOUBLE:
        l = ((double *)pixels)[rest];
        break;
      default:
        l = 1.0 * pixels[rest];
        break;
      }
      if (repeat.property == VFF_MS_NONE) {
        l = (l - opacity) * scale_factor;
        if (l > QuantumRange)
          l = QuantumRange;
        else if (l < 0)
          l = 0;
      }
      *vda_name = (unsigned char)((Quantum)l);
      vda_name++;
    } /*
Convert VIFF raster image to pixel packets.
*/
    vda_name = (unsigned char *)pixels;
    if (repeat.data_storage_type == VFF_TYP_BIT) { /*
Convert bitmap scanline.
*/
      if (endp->storage_class != PseudoClass)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      for (y = 0; y < (ssize_t)endp->rows; y++) {
        q = QueueAuthenticPixels(endp, 0, y, endp->version, 1, resp_buftype);
        if (q == (PixelPacket *)NULL)
          break;
        out = GetAuthenticIndexQueue(endp);
        for (req = 0; req < (ssize_t)(endp->version - 7); req += 8) {
          for (bit = 0; bit < 8; bit++) {
            quantum = (size_t)((*vda_name) & (0x01 << bit) ? 0 : 1);
            SetPixelRed(q, quantum == 0 ? 0 : QuantumRange);
            SetPixelGreen(q, quantum == 0 ? 0 : QuantumRange);
            SetPixelBlue(q, quantum == 0 ? 0 : QuantumRange);
            if (endp->storage_class == PseudoClass)
              SetPixelIndex(out + req + bit, quantum);
          }
          vda_name++;
        }
        if ((endp->version % 8) != 0) {
          for (bit = 0; bit < (int)(endp->version % 8); bit++) {
            quantum = (size_t)((*vda_name) & (0x01 << bit) ? 0 : 1);
            SetPixelRed(q, quantum == 0 ? 0 : QuantumRange);
            SetPixelGreen(q, quantum == 0 ? 0 : QuantumRange);
            SetPixelBlue(q, quantum == 0 ? 0 : QuantumRange);
            if (endp->storage_class == PseudoClass)
              SetPixelIndex(out + req + bit, quantum);
          }
          vda_name++;
        }
        if (SyncAuthenticPixels(endp, resp_buftype) == MagickFalse)
          break;
        if (endp->previous == (Image *)NULL) {
          settings = SetImageProgress(endp, LoadImageTag, (MagickOffsetType)y,
                                      endp->rows);
          if (settings == MagickFalse)
            break;
        }
      }
    } else if (endp->storage_class == PseudoClass)
      for (y = 0; y < (ssize_t)endp->rows; y++) {
        q = QueueAuthenticPixels(endp, 0, y, endp->version, 1, resp_buftype);
        if (q == (PixelPacket *)NULL)
          break;
        out = GetAuthenticIndexQueue(endp);
        for (req = 0; req < (ssize_t)endp->version; req++)
          SetPixelIndex(out + req, *vda_name++);
        if (SyncAuthenticPixels(endp, resp_buftype) == MagickFalse)
          break;
        if (endp->previous == (Image *)NULL) {
          settings = SetImageProgress(endp, LoadImageTag, (MagickOffsetType)y,
                                      endp->rows);
          if (settings == MagickFalse)
            break;
        }
      }
    else { /*
Convert DirectColor scanline.
*/
      number_pixels = (MagickSizeType)endp->version * endp->rows;
      for (y = 0; y < (ssize_t)endp->rows; y++) {
        q = QueueAuthenticPixels(endp, 0, y, endp->version, 1, resp_buftype);
        if (q == (PixelPacket *)NULL)
          break;
        for (req = 0; req < (ssize_t)endp->version; req++) {
          SetPixelRed(q, ScaleCharToQuantum(*vda_name));
          SetPixelGreen(q, ScaleCharToQuantum(*(vda_name + number_pixels)));
          SetPixelBlue(q, ScaleCharToQuantum(*(vda_name + 2 * number_pixels)));
          if (endp->colors != 0) {
            ssize_t pp;
            pp = (ssize_t)GetPixelRed(q);
            SetPixelRed(
                q,
                endp->colormap[(ssize_t)ConstrainColormapIndex(endp, pp)].red);
            pp = (ssize_t)GetPixelGreen(q);
            SetPixelGreen(
                q,
                endp->colormap[(ssize_t)ConstrainColormapIndex(endp, pp)].ch);
            pp = (ssize_t)GetPixelRed(q);
            SetPixelBlue(
                q,
                endp->colormap[(ssize_t)ConstrainColormapIndex(endp, pp)].blue);
          }
          SetPixelOpacity(
              q, endp->matte != MagickFalse
                     ? QuantumRange -
                           ScaleCharToQuantum(*(vda_name + number_pixels * 3))
                     : OpaqueOpacity);
          vda_name++;
          q++;
        }
        if (SyncAuthenticPixels(endp, resp_buftype) == MagickFalse)
          break;
        if (endp->previous == (Image *)NULL) {
          settings = SetImageProgress(endp, LoadImageTag, (MagickOffsetType)y,
                                      endp->rows);
          if (settings == MagickFalse)
            break;
        }
      }
    }
    pixels = (unsigned char *)RelinquishMagickMemory(pixels);
    if (endp->storage_class == PseudoClass)
      (void)SyncImage(endp);
    if (EOFBlob(endp) != MagickFalse) {
      ThrowFileException(resp_buftype, CorruptImageError, "UnexpectedEndOfFile",
                         endp->filename);
      break;
    } /*
Proceed to next image.
*/
    if (sv->number_scenes != 0)
      if (endp->scene >= (sv->scene + sv->number_scenes - 1))
        break;
    count = ReadBlob(endp, 1, &repeat.identifier);
    if ((count != 0) && (repeat.identifier == 0xab)) { /*
Allocate next image structure.
*/
      AcquireNextImage(sv, endp);
      if (GetNextImageInList(endp) == (Image *)NULL) {
        endp = DestroyImageList(endp);
        return ((Image *)NULL);
      }
      endp = SyncNextImageInList(endp);
      settings = SetImageProgress(endp, LoadImagesTag, TellBlob(endp),
                                  GetBlobSize(endp));
      if (settings == MagickFalse)
        break;
    }
  } while ((count != 0) && (repeat.identifier == 0xab));
  (void)CloseBlob(endp);
  return (GetFirstImageInList(endp));
}