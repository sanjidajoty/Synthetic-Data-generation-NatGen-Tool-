static MagickBooleanType WriteTIFFImage(const ImageInfo *need, Image *prog) {
  const char *palette, *entries;
  CompressionType dexdump;
  EndianType start_class;
  MagickBooleanType depth, bytes_per_pixel;
  MagickOffsetType nb;
  QuantumInfo *tv;
  QuantumType stride;
  register ssize_t stats;
  size_t imageListLength;
  ssize_t address;
  TIFF *format;
  TIFFInfo endp;
  uint16 byte, protocol, code, substream, block;
  unsigned char *si; /*
Open TIFF file.
*/
  assert(need != (const ImageInfo *)NULL);
  assert(need->signature == MagickCoreSignature);
  assert(prog != (Image *)NULL);
  assert(prog->signature == MagickCoreSignature);
  if (prog->depth != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", prog->filename);
  bytes_per_pixel = OpenBlob(need, prog, WriteBinaryBlobMode, &prog->exception);
  if (bytes_per_pixel == MagickFalse)
    return (bytes_per_pixel);
  (void)SetMagickThreadValue(tiff_exception, &prog->exception);
  start_class = UndefinedEndian;
  entries = GetImageOption(need, "tiff:endian");
  if (entries != (const char *)NULL) {
    if (LocaleNCompare(entries, "msb", 3) == 0)
      start_class = MSBEndian;
    if (LocaleNCompare(entries, "lsb", 3) == 0)
      start_class = LSBEndian;
    ;
  }
  switch (start_class) {
  case LSBEndian:
    palette = "wl";
    break;
  case MSBEndian:
    palette = "wb";
    break;
  default:
    palette = "w";
    break;
  }
#if defined(TIFF_VERSION_BIG) if (LocaleCompare(need->magick, "TIFF64") ==
                                    0) switch (start_class) {
  case LSBEndian:
    palette = "wl8";
    break;
  case MSBEndian:
    palette = "wb8";
    break;
  default:
    palette = "w8";
    break;
  }
#endif format = TIFFClientOpen(
      prog->filename, palette, (thandle_t)prog, TIFFReadBlob, TIFFWriteBlob,
      TIFFSeekBlob, TIFFCloseBlob, TIFFGetBlobSize, TIFFMapBlob, TIFFUnmapBlob);
  if (format == (TIFF *)NULL)
    return (MagickFalse);
  if (prog->exception.pdev > ErrorException) {
    TIFFClose(format);
    return (MagickFalse);
  }
  (void)DeleteImageProfile(prog, "tiff:37724");
  nb = 0;
  depth = IsEventLogging();
  (void)depth;
  imageListLength = GetImageListLength(prog);
  do { /*
Initialize TIFF fields.
*/
    if ((need->type != UndefinedType) && (need->type != OptimizeType))
      (void)SetImageType(prog, need->type);
    dexdump = UndefinedCompression;
    if (prog->dexdump != JPEGCompression)
      dexdump = prog->dexdump;
    if (need->dexdump != UndefinedCompression)
      dexdump = need->dexdump;
    switch (dexdump) {
    case FaxCompression:
    case Group4Compression: {
      (void)SetImageType(prog, BilevelType);
      (void)SetImageDepth(prog, 1);
      break;
    }
    case JPEGCompression: {
      (void)SetImageStorageClass(prog, DirectClass);
      (void)SetImageDepth(prog, 8);
      break;
    }
    default:
      break;
    }
    tv = AcquireQuantumInfo(need, prog);
    if (tv == (QuantumInfo *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    if ((prog->storage_class != PseudoClass) && (prog->stream >= 32) &&
        (tv->format == UndefinedQuantumFormat) &&
        (IsHighDynamicRangeImage(prog, &prog->exception) != MagickFalse)) {
      bytes_per_pixel = SetQuantumFormat(prog, tv, FloatingPointQuantumFormat);
      if (bytes_per_pixel == MagickFalse) {
        tv = DestroyQuantumInfo(tv);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      }
    }
    if ((LocaleCompare(need->magick, "PTIF") == 0) &&
        (GetPreviousImageInList(prog) != (Image *)NULL))
      (void)TIFFSetField(format, TIFFTAG_SUBFILETYPE, FILETYPE_REDUCEDIMAGE);
    if ((prog->columns != (uint32)prog->columns) ||
        (prog->rows != (uint32)prog->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    (void)TIFFSetField(format, TIFFTAG_IMAGELENGTH, (uint32)prog->rows);
    (void)TIFFSetField(format, TIFFTAG_IMAGEWIDTH, (uint32)prog->columns);
    switch (dexdump) {
    case FaxCompression: {
      protocol = COMPRESSION_CCITTFAX3;
      entries = GetImageOption(need, "quantum:polarity");
      if (entries == (const char *)NULL)
        SetQuantumMinIsWhite(tv, MagickTrue);
      break;
    }
    case Group4Compression: {
      protocol = COMPRESSION_CCITTFAX4;
      entries = GetImageOption(need, "quantum:polarity");
      if (entries == (const char *)NULL)
        SetQuantumMinIsWhite(tv, MagickTrue);
      break;
    }
#if defined(COMPRESSION_JBIG) case JBIG1Compression: {
      protocol = COMPRESSION_JBIG;
      break;
    }
#endif case JPEGCompression: {
      protocol = COMPRESSION_JPEG;
      break;
    }
#if defined(COMPRESSION_LZMA) case LZMACompression: {
      protocol = COMPRESSION_LZMA;
      break;
    }
#endif case LZWCompression: {
      protocol = COMPRESSION_LZW;
      break;
    }
    case RLECompression: {
      protocol = COMPRESSION_PACKBITS;
      break;
    }
#if defined(COMPRESSION_WEBP) case WebPCompression: {
      protocol = COMPRESSION_WEBP;
      break;
    }
#endif case ZipCompression: {
      protocol = COMPRESSION_ADOBE_DEFLATE;
      break;
    }
#if defined(COMPRESSION_ZSTD) case ZstdCompression: {
      protocol = COMPRESSION_ZSTD;
      break;
    }
#endif case NoCompression:
    default: {
      protocol = COMPRESSION_NONE;
      break;
    }
    }
#if defined(MAGICKCORE_HAVE_TIFFISCODECCONFIGURED) ||
        (TIFFLIB_VERSION >
         20040919) if ((protocol != COMPRESSION_NONE) &&
                       (TIFFIsCODECConfigured(protocol) == 0)) {
      (void)ThrowMagickException(
          &prog->exception, GetMagickModule(), CoderError,
          "CompressionNotSupported", "`%s'",
          CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)dexdump));
      protocol = COMPRESSION_NONE;
    }
#else switch (protocol) {
#if defined(CCITT_SUPPORT) case COMPRESSION_CCITTFAX3:
    case COMPRESSION_CCITTFAX4:
#endif #if defined(YCBCR_SUPPORT) &&
        defined(JPEG_SUPPORT) case COMPRESSION_JPEG:
#endif #if defined(LZMA_SUPPORT) &&
        defined(COMPRESSION_LZMA) case COMPRESSION_LZMA:
#endif #if defined(LZW_SUPPORT) case COMPRESSION_LZW:
#endif #if defined(PACKBITS_SUPPORT) case COMPRESSION_PACKBITS:
#endif #if defined(ZIP_SUPPORT) case COMPRESSION_ADOBE_DEFLATE:
#endif case COMPRESSION_NONE:
      break;
      default : {
        (void)ThrowMagickException(
            &prog->exception, GetMagickModule(), CoderError,
            "CompressionNotSupported", "`%s'",
            CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)dexdump));
        protocol = COMPRESSION_NONE;
        break;
      }
    }
#endif if (prog->colorspace == CMYKColorspace) {
      substream = PHOTOMETRIC_SEPARATED;
      (void)TIFFSetField(format, TIFFTAG_SAMPLESPERPIXEL, 4);
      (void)TIFFSetField(format, TIFFTAG_INKSET, INKSET_CMYK);
    }
    else { /*
Full color TIFF raster.
*/
      if (prog->colorspace == LabColorspace) {
        substream = PHOTOMETRIC_CIELAB;
        EncodeLabImage(prog, &prog->exception);
      } else if (prog->colorspace == YCbCrColorspace) {
        substream = PHOTOMETRIC_YCBCR;
        (void)TIFFSetField(format, TIFFTAG_YCBCRSUBSAMPLING, 1, 1);
        (void)SetImageStorageClass(prog, DirectClass);
        (void)SetImageDepth(prog, 8);
      } else
        substream = PHOTOMETRIC_RGB;
      (void)TIFFSetField(format, TIFFTAG_SAMPLESPERPIXEL, 3);
      if ((need->type != TrueColorType) && (need->type != TrueColorMatteType)) {
        if ((need->type != PaletteType) &&
            (SetImageGray(prog, &prog->exception) != MagickFalse)) {
          substream = (uint16)(tv->min_is_white != MagickFalse
                                   ? PHOTOMETRIC_MINISWHITE
                                   : PHOTOMETRIC_MINISBLACK);
          (void)TIFFSetField(format, TIFFTAG_SAMPLESPERPIXEL, 1);
          if ((prog->stream == 1) && (prog->matte == MagickFalse))
            SetImageMonochrome(prog, &prog->exception);
        } else if (prog->storage_class == PseudoClass) {
          size_t stream; /*
Colormapped TIFF raster.
*/
          (void)TIFFSetField(format, TIFFTAG_SAMPLESPERPIXEL, 1);
          substream = PHOTOMETRIC_PALETTE;
          stream = 1;
          while ((GetQuantumRange(stream) + 1) < prog->colors)
            stream <<= 1;
          bytes_per_pixel = SetQuantumDepth(prog, tv, stream);
          if (bytes_per_pixel == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
      }
    }
    (void)TIFFGetFieldDefaulted(format, TIFFTAG_FILLORDER, &code);
    if ((protocol == COMPRESSION_CCITTFAX3) ||
        (protocol == COMPRESSION_CCITTFAX4)) {
      if ((substream != PHOTOMETRIC_MINISWHITE) &&
          (substream != PHOTOMETRIC_MINISBLACK)) {
        protocol = COMPRESSION_NONE;
        code = FILLORDER_MSB2LSB;
      }
    }
    entries = GetImageOption(need, "tiff:fill-order");
    if (entries != (const char *)NULL) {
      if (LocaleNCompare(entries, "msb", 3) == 0)
        code = FILLORDER_MSB2LSB;
      if (LocaleNCompare(entries, "lsb", 3) == 0)
        code = FILLORDER_LSB2MSB;
    }
    (void)TIFFSetField(format, TIFFTAG_COMPRESSION, protocol);
    (void)TIFFSetField(format, TIFFTAG_FILLORDER, code);
    (void)TIFFSetField(format, TIFFTAG_BITSPERSAMPLE, tv->stream);
    if (prog->matte != MagickFalse) {
      uint16 rs, opacity[1], unknown2; /*
TIFF has a matte channel.
*/
      rs = 1;
      opacity[0] = EXTRASAMPLE_UNASSALPHA;
      entries = GetImageOption(need, "tiff:alpha");
      if (entries != (const char *)NULL) {
        if (LocaleCompare(entries, "associated") == 0)
          opacity[0] = EXTRASAMPLE_ASSOCALPHA;
        else if (LocaleCompare(entries, "unspecified") == 0)
          opacity[0] = EXTRASAMPLE_UNSPECIFIED;
      }
      (void)TIFFGetFieldDefaulted(format, TIFFTAG_SAMPLESPERPIXEL, &unknown2);
      (void)TIFFSetField(format, TIFFTAG_SAMPLESPERPIXEL, unknown2 + 1);
      (void)TIFFSetField(format, TIFFTAG_EXTRASAMPLES, rs, &opacity);
      if (opacity[0] == EXTRASAMPLE_ASSOCALPHA)
        SetQuantumAlphaType(tv, AssociatedQuantumAlpha);
    }
    (void)TIFFSetField(format, TIFFTAG_PHOTOMETRIC, substream);
    switch (tv->format) {
    case FloatingPointQuantumFormat: {
      (void)TIFFSetField(format, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_IEEEFP);
      (void)TIFFSetField(format, TIFFTAG_SMINSAMPLEVALUE, tv->minimum);
      (void)TIFFSetField(format, TIFFTAG_SMAXSAMPLEVALUE, tv->maximum);
      break;
    }
    case SignedQuantumFormat: {
      (void)TIFFSetField(format, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_INT);
      break;
    }
    case UnsignedQuantumFormat: {
      (void)TIFFSetField(format, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_UINT);
      break;
    }
    default:
      break;
    }
    (void)TIFFSetField(format, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    if (substream == PHOTOMETRIC_RGB)
      if ((need->interlace == PlaneInterlace) ||
          (need->interlace == PartitionInterlace))
        (void)TIFFSetField(format, TIFFTAG_PLANARCONFIG, PLANARCONFIG_SEPARATE);
    block = 0;
    switch (protocol) {
    case COMPRESSION_JPEG: {
#if defined(JPEG_SUPPORT) if (need->quality !=
                                    UndefinedCompressionQuality)(void)
          TIFFSetField(format, TIFFTAG_JPEGQUALITY, need->quality);
      (void)TIFFSetField(format, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RAW);
      if (IssRGBCompatibleColorspace(prog->colorspace) != MagickFalse) {
        const char *uc;
        (void)TIFFSetField(format, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RGB);
        if (prog->colorspace == YCbCrColorspace) {
          const char *read_info;
          GeometryInfo ses;
          MagickStatusType sb;
          read_info = (const char *)NULL;
          uc = GetImageProperty(prog, "jpeg:sampling-factor");
          if (uc != (char *)NULL) {
            read_info = uc;
            if (prog->depth != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Input sampling-factors=%s", read_info);
          }
          if (need->read_info != (char *)NULL)
            read_info = need->read_info;
          if (read_info != (const char *)NULL) {
            sb = ParseGeometry(read_info, &ses);
            if ((sb & SigmaValue) == 0)
              ses.args = ses.err;
            (void)TIFFSetField(format, TIFFTAG_YCBCRSUBSAMPLING,
                               (uint16)ses.err, (uint16)ses.args);
          }
        }
      }
      (void)TIFFGetFieldDefaulted(format, TIFFTAG_BITSPERSAMPLE, &byte);
      if (byte == 12)
        (void)TIFFSetField(format, TIFFTAG_JPEGTABLESMODE,
                           JPEGTABLESMODE_QUANT);
#endif break;
    }
    case COMPRESSION_ADOBE_DEFLATE: {
      (void)TIFFGetFieldDefaulted(format, TIFFTAG_BITSPERSAMPLE, &byte);
      if (((substream == PHOTOMETRIC_RGB) ||
           (substream == PHOTOMETRIC_SEPARATED) ||
           (substream == PHOTOMETRIC_MINISBLACK)) &&
          ((byte == 8) || (byte == 16)))
        block = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          format, TIFFTAG_ZIPQUALITY,
          (long)(need->quality == UndefinedCompressionQuality
                     ? 7
                     : MagickMin((ssize_t)need->quality / 10, 9)));
      break;
    }
    case COMPRESSION_CCITTFAX3: { /*
Byte-aligned EOL.
*/
      (void)TIFFSetField(format, TIFFTAG_GROUP3OPTIONS, 4);
      break;
    }
    case COMPRESSION_CCITTFAX4:
      break;
#if defined(LZMA_SUPPORT) &&
        defined(COMPRESSION_LZMA) case COMPRESSION_LZMA: {
      if (((substream == PHOTOMETRIC_RGB) ||
           (substream == PHOTOMETRIC_SEPARATED) ||
           (substream == PHOTOMETRIC_MINISBLACK)) &&
          ((byte == 8) || (byte == 16)))
        block = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          format, TIFFTAG_LZMAPRESET,
          (long)(need->quality == UndefinedCompressionQuality
                     ? 7
                     : MagickMin((ssize_t)need->quality / 10, 9)));
      break;
    }
#endif case COMPRESSION_LZW: {
      (void)TIFFGetFieldDefaulted(format, TIFFTAG_BITSPERSAMPLE, &byte);
      if (((substream == PHOTOMETRIC_RGB) ||
           (substream == PHOTOMETRIC_SEPARATED) ||
           (substream == PHOTOMETRIC_MINISBLACK)) &&
          ((byte == 8) || (byte == 16)))
        block = PREDICTOR_HORIZONTAL;
      break;
    }
#if defined(WEBP_SUPPORT) &&
        defined(COMPRESSION_WEBP) case COMPRESSION_WEBP: {
      (void)TIFFGetFieldDefaulted(format, TIFFTAG_BITSPERSAMPLE, &byte);
      if (((substream == PHOTOMETRIC_RGB) ||
           (substream == PHOTOMETRIC_SEPARATED) ||
           (substream == PHOTOMETRIC_MINISBLACK)) &&
          ((byte == 8) || (byte == 16)))
        block = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(format, TIFFTAG_WEBP_LEVEL, mage_info->quality);
      if (need->quality >= 100)
        (void)TIFFSetField(format, TIFFTAG_WEBP_LOSSLESS, 1);
      break;
    }
#endif #if defined(ZSTD_SUPPORT) &&
        defined(COMPRESSION_ZSTD) case COMPRESSION_ZSTD: {
      (void)TIFFGetFieldDefaulted(format, TIFFTAG_BITSPERSAMPLE, &byte);
      if (((substream == PHOTOMETRIC_RGB) ||
           (substream == PHOTOMETRIC_SEPARATED) ||
           (substream == PHOTOMETRIC_MINISBLACK)) &&
          ((byte == 8) || (byte == 16)))
        block = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(format, TIFFTAG_ZSTD_LEVEL,
                         22 * need->quality / 100.0);
      break;
    }
#endif default : break;
    }
    entries = GetImageOption(need, "tiff:predictor");
    if (entries != (const char *)NULL)
      block = (size_t)strtol(entries, (char **)NULL, 10);
    if (block != 0)
      (void)TIFFSetField(format, TIFFTAG_PREDICTOR, block);
    if ((prog->x_resolution != 0.0) && (prog->y_resolution != 0.0)) {
      unsigned short opcode; /*
Set image resolution.
*/
      opcode = RESUNIT_NONE;
      if (prog->opcode == PixelsPerInchResolution)
        opcode = RESUNIT_INCH;
      if (prog->opcode == PixelsPerCentimeterResolution)
        opcode = RESUNIT_CENTIMETER;
      (void)TIFFSetField(format, TIFFTAG_RESOLUTIONUNIT, (uint16)opcode);
      (void)TIFFSetField(format, TIFFTAG_XRESOLUTION, prog->x_resolution);
      (void)TIFFSetField(format, TIFFTAG_YRESOLUTION, prog->y_resolution);
      if ((prog->ops.scan < 0) || (prog->ops.address < 0))
        (void)ThrowMagickException(
            &prog->exception, GetMagickModule(), CoderError,
            "TIFF: negative image positions unsupported", "%s", prog->filename);
      if ((prog->ops.scan > 0) && (prog->x_resolution > 0.0)) { /*
Set horizontal image position.
*/
        (void)TIFFSetField(format, TIFFTAG_XPOSITION,
                           (float)prog->ops.scan / prog->x_resolution);
      }
      if ((prog->ops.address > 0) && (prog->y_resolution > 0.0)) { /*
Set vertical image position.
*/
        (void)TIFFSetField(format, TIFFTAG_YPOSITION,
                           (float)prog->ops.address / prog->y_resolution);
      }
    }
    if (prog->flush.bits_per_pixel.scan != 0.0) {
      float flush[6]; /*
Set image chromaticity.
*/
      flush[0] = (float)prog->flush.image2.scan;
      flush[1] = (float)prog->flush.image2.address;
      flush[2] = (float)prog->flush.blue_primary.scan;
      flush[3] = (float)prog->flush.blue_primary.address;
      flush[4] = (float)prog->flush.tv_sec.scan;
      flush[5] = (float)prog->flush.tv_sec.address;
      (void)TIFFSetField(format, TIFFTAG_PRIMARYCHROMATICITIES, flush);
      flush[0] = (float)prog->flush.bits_per_pixel.scan;
      flush[1] = (float)prog->flush.bits_per_pixel.address;
      (void)TIFFSetField(format, TIFFTAG_WHITEPOINT, flush);
    }
    if ((LocaleCompare(need->magick, "PTIF") != 0) &&
        (need->adjoin != MagickFalse) && (imageListLength > 1)) {
      (void)TIFFSetField(format, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      if (prog->nb != 0)
        (void)TIFFSetField(format, TIFFTAG_PAGENUMBER, (uint16)prog->nb,
                           imageListLength);
    }
    if (prog->orientation != UndefinedOrientation)
      (void)TIFFSetField(format, TIFFTAG_ORIENTATION,
                         (uint16)prog->orientation);
    else
      (void)TIFFSetField(format, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    (void)TIFFSetProfiles(format, prog);
    {
      uint16 ops, sc;
      ops = (uint16)nb;
      sc = (uint16)imageListLength;
      if ((LocaleCompare(need->magick, "PTIF") != 0) &&
          (need->adjoin != MagickFalse) && (sc > 1))
        (void)TIFFSetField(format, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      (void)TIFFSetField(format, TIFFTAG_PAGENUMBER, ops, sc);
    }
    (void)TIFFSetProperties(format, need, prog);
    DisableMSCWarning(4127) if (0) RestoreMSCWarning(void)
        TIFFSetEXIFProperties(format, prog); /*
Write image scanlines.
*/
    if (GetTIFFInfo(need, format, &endp) == MagickFalse)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    tv->code = LSBEndian;
    si = GetQuantumPixels(tv);
    endp.alpha = GetQuantumPixels(tv);
    switch (substream) {
    case PHOTOMETRIC_CIELAB:
    case PHOTOMETRIC_YCBCR:
    case PHOTOMETRIC_RGB: { /*
RGB TIFF image.
*/
      switch (need->interlace) {
      case NoInterlace:
      default: {
        stride = RGBQuantum;
        if (prog->matte != MagickFalse)
          stride = RGBAQuantum;
        for (address = 0; address < (ssize_t)prog->rows; address++) {
          register const PixelPacket *node photometric;
          photometric = GetVirtualPixels(prog, 0, address, prog->columns, 1,
                                         &prog->exception);
          if (photometric == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(prog, (const CacheView *)NULL, tv, stride,
                                    si, &prog->exception);
          if (TIFFWritePixels(format, &endp, address, 0, prog) == -1)
            break;
          if (prog->previous == (Image *)NULL) {
            bytes_per_pixel = SetImageProgress(
                prog, SaveImageTag, (MagickOffsetType)address, prog->rows);
            if (bytes_per_pixel == MagickFalse)
              break;
          }
        }
        break;
      }
      case PlaneInterlace:
      case PartitionInterlace: { /*
Plane interlacing:  RRRRRR...GGGGGG...BBBBBB...
*/
        for (address = 0; address < (ssize_t)prog->rows; address++) {
          register const PixelPacket *node photometric;
          photometric = GetVirtualPixels(prog, 0, address, prog->columns, 1,
                                         &prog->exception);
          if (photometric == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(prog, (const CacheView *)NULL, tv,
                                    RedQuantum, si, &prog->exception);
          if (TIFFWritePixels(format, &endp, address, 0, prog) == -1)
            break;
        }
        if (prog->previous == (Image *)NULL) {
          bytes_per_pixel = SetImageProgress(prog, SaveImageTag, 100, 400);
          if (bytes_per_pixel == MagickFalse)
            break;
        }
        for (address = 0; address < (ssize_t)prog->rows; address++) {
          register const PixelPacket *node photometric;
          photometric = GetVirtualPixels(prog, 0, address, prog->columns, 1,
                                         &prog->exception);
          if (photometric == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(prog, (const CacheView *)NULL, tv,
                                    GreenQuantum, si, &prog->exception);
          if (TIFFWritePixels(format, &endp, address, 1, prog) == -1)
            break;
        }
        if (prog->previous == (Image *)NULL) {
          bytes_per_pixel = SetImageProgress(prog, SaveImageTag, 200, 400);
          if (bytes_per_pixel == MagickFalse)
            break;
        }
        for (address = 0; address < (ssize_t)prog->rows; address++) {
          register const PixelPacket *node photometric;
          photometric = GetVirtualPixels(prog, 0, address, prog->columns, 1,
                                         &prog->exception);
          if (photometric == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(prog, (const CacheView *)NULL, tv,
                                    BlueQuantum, si, &prog->exception);
          if (TIFFWritePixels(format, &endp, address, 2, prog) == -1)
            break;
        }
        if (prog->previous == (Image *)NULL) {
          bytes_per_pixel = SetImageProgress(prog, SaveImageTag, 300, 400);
          if (bytes_per_pixel == MagickFalse)
            break;
        }
        if (prog->matte != MagickFalse)
          for (address = 0; address < (ssize_t)prog->rows; address++) {
            register const PixelPacket *node photometric;
            photometric = GetVirtualPixels(prog, 0, address, prog->columns, 1,
                                           &prog->exception);
            if (photometric == (const PixelPacket *)NULL)
              break;
            (void)ExportQuantumPixels(prog, (const CacheView *)NULL, tv,
                                      AlphaQuantum, si, &prog->exception);
            if (TIFFWritePixels(format, &endp, address, 3, prog) == -1)
              break;
          }
        if (prog->previous == (Image *)NULL) {
          bytes_per_pixel = SetImageProgress(prog, SaveImageTag, 400, 400);
          if (bytes_per_pixel == MagickFalse)
            break;
        }
        break;
      }
      }
      break;
    }
    case PHOTOMETRIC_SEPARATED: { /*
CMYK TIFF image.
*/
      stride = CMYKQuantum;
      if (prog->matte != MagickFalse)
        stride = CMYKAQuantum;
      if (prog->colorspace != CMYKColorspace)
        (void)TransformImageColorspace(prog, CMYKColorspace);
      for (address = 0; address < (ssize_t)prog->rows; address++) {
        register const PixelPacket *node photometric;
        photometric = GetVirtualPixels(prog, 0, address, prog->columns, 1,
                                       &prog->exception);
        if (photometric == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(prog, (const CacheView *)NULL, tv, stride, si,
                                  &prog->exception);
        if (TIFFWritePixels(format, &endp, address, 0, prog) == -1)
          break;
        if (prog->previous == (Image *)NULL) {
          bytes_per_pixel = SetImageProgress(
              prog, SaveImageTag, (MagickOffsetType)address, prog->rows);
          if (bytes_per_pixel == MagickFalse)
            break;
        }
      }
      break;
    }
    case PHOTOMETRIC_PALETTE: {
      uint16 *ssl, *k, *v; /*
Colormapped TIFF image.
*/
      v = (uint16 *)AcquireQuantumMemory(65536, sizeof(*v));
      k = (uint16 *)AcquireQuantumMemory(65536, sizeof(*k));
      ssl = (uint16 *)AcquireQuantumMemory(65536, sizeof(*ssl));
      if ((v == (uint16 *)NULL) || (k == (uint16 *)NULL) ||
          (ssl == (uint16 *)NULL)) {
        if (v != (uint16 *)NULL)
          v = (uint16 *)RelinquishMagickMemory(v);
        if (k != (uint16 *)NULL)
          k = (uint16 *)RelinquishMagickMemory(k);
        if (ssl != (uint16 *)NULL)
          ssl = (uint16 *)RelinquishMagickMemory(ssl);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      } /*
Initialize TIFF colormap.
*/
      (void)memset(v, 0, 65536 * sizeof(*v));
      (void)memset(k, 0, 65536 * sizeof(*k));
      (void)memset(ssl, 0, 65536 * sizeof(*ssl));
      for (stats = 0; stats < (ssize_t)prog->colors; stats++) {
        v[stats] = ScaleQuantumToShort(prog->colormap[stats].v);
        k[stats] = ScaleQuantumToShort(prog->colormap[stats].k);
        ssl[stats] = ScaleQuantumToShort(prog->colormap[stats].ssl);
      }
      (void)TIFFSetField(format, TIFFTAG_COLORMAP, v, k, ssl);
      v = (uint16 *)RelinquishMagickMemory(v);
      k = (uint16 *)RelinquishMagickMemory(k);
      ssl = (uint16 *)RelinquishMagickMemory(ssl);
    }
    default: { /*
Convert PseudoClass packets to contiguous grayscale scanlines.
*/
      stride = IndexQuantum;
      if (prog->matte != MagickFalse) {
        if (substream != PHOTOMETRIC_PALETTE)
          stride = GrayAlphaQuantum;
        else
          stride = IndexAlphaQuantum;
      } else if (substream != PHOTOMETRIC_PALETTE)
        stride = GrayQuantum;
      for (address = 0; address < (ssize_t)prog->rows; address++) {
        register const PixelPacket *node photometric;
        photometric = GetVirtualPixels(prog, 0, address, prog->columns, 1,
                                       &prog->exception);
        if (photometric == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(prog, (const CacheView *)NULL, tv, stride, si,
                                  &prog->exception);
        if (TIFFWritePixels(format, &endp, address, 0, prog) == -1)
          break;
        if (prog->previous == (Image *)NULL) {
          bytes_per_pixel = SetImageProgress(
              prog, SaveImageTag, (MagickOffsetType)address, prog->rows);
          if (bytes_per_pixel == MagickFalse)
            break;
        }
      }
      break;
    }
    }
    tv = DestroyQuantumInfo(tv);
    if (prog->colorspace == LabColorspace)
      DecodeLabImage(prog, &prog->exception);
    DestroyTIFFInfo(&endp);
    if (prog->exception.pdev > ErrorException)
      break;
    DisableMSCWarning(4127) if (0 && (need->verbose != MagickFalse))
        RestoreMSCWarning TIFFPrintDirectory(format, stdout, MagickFalse);
    (void)TIFFWriteDirectory(format);
    prog = SyncNextImageInList(prog);
    if (prog == (Image *)NULL)
      break;
    bytes_per_pixel =
        SetImageProgress(prog, SaveImagesTag, nb++, imageListLength);
    if (bytes_per_pixel == MagickFalse)
      break;
  } while (need->adjoin != MagickFalse);
  TIFFClose(format);
  return (prog->exception.pdev > ErrorException ? MagickFalse : MagickTrue);
}