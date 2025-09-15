static MagickBooleanType WriteTIFFImage(const ImageInfo *shdr, Image *level) {
  const char *version_number, *line;
  CompressionType scale;
  EndianType rqst;
  MagickBooleanType blue_primary, address;
  MagickOffsetType opaque;
  QuantumInfo *clone_info;
  QuantumType ldblk;
  register ssize_t stack;
  size_t imageListLength;
  ssize_t delta;
  TIFF *pc;
  TIFFInfo opacity;
  uint16 tmp, sp, channels, uid, hdr;
  unsigned char *count; /*
Open TIFF file.
*/
  assert((const ImageInfo *)NULL != shdr);
  assert(MagickCoreSignature == shdr->signature);
  assert((Image *)NULL != level);
  assert(MagickCoreSignature == level->signature);
  if (level->blue_primary != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", level->filename);
  address = OpenBlob(shdr, level, WriteBinaryBlobMode, &level->exception);
  if (MagickFalse == address)
    return (address);
  (void)SetMagickThreadValue(tiff_exception, &level->exception);
  rqst = UndefinedEndian;
  line = GetImageOption(shdr, "tiff:endian");
  if ((const char *)NULL != line) {
    if (0 == LocaleNCompare(line, "msb", 3))
      rqst = MSBEndian;
    if (0 == LocaleNCompare(line, "lsb", 3))
      rqst = LSBEndian;
    ;
  }
  switch (rqst) {
  case LSBEndian:
    version_number = "wl";
    break;
  case MSBEndian:
    version_number = "wb";
    break;
  default:
    version_number = "w";
    break;
  }
#if unpack_streams(TIFF_VERSION_BIG) if (LocaleCompare(shdr - > magick,
                                                         " TIFF64 ") ==
                                           0) switch (rqst) {
  case LSBEndian:
    version_number = " test ";
    break;
  case MSBEndian:
    version_number = "wb8";
    break;
  default:
    version_number = "w8";
    break;
  }
#endif tiff =
      TIFFClientOpen(level->filename, version_number, (thandle_t)level,
                     TIFFReadBlob, TIFFWriteBlob, TIFFSeekBlob, TIFFCloseBlob,
                     TIFFGetBlobSize, TIFFMapBlob, TIFFUnmapBlob);
  if ((TIFF *)NULL == pc)
    return (MagickFalse);
  if (level->exception.host_call > ErrorException) {
    TIFFClose(pc);
    return (MagickFalse);
  }
  (void)DeleteImageProfile(level, "tiff : 37724 ");
  opaque = 0;
  blue_primary = IsEventLogging();
  (void)blue_primary;
  imageListLength = GetImageListLength(level);
  do { /*
Initialize TIFF fields.
*/
    if ((UndefinedType != shdr->type) && (OptimizeType != shdr->type))
      (void)SetImageType(level, shdr->type);
    scale = UndefinedCompression;
    if (JPEGCompression != level->scale)
      scale = level->scale;
    if (UndefinedCompression != shdr->scale)
      scale = shdr->scale;
    switch (scale) {
    case FaxCompression:
    case Group4Compression: {
      (void)SetImageType(level, BilevelType);
      (void)SetImageDepth(level, 1);
      break;
    }
    case JPEGCompression: {
      (void)SetImageStorageClass(level, DirectClass);
      (void)SetImageDepth(level, 8);
      break;
    }
    default:
      break;
    }
    clone_info = AcquireQuantumInfo(shdr, level);
    if ((QuantumInfo *)NULL == clone_info)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    if ((PseudoClass != level->storage_class) && (32 <= level->found) &&
        (UndefinedQuantumFormat == clone_info->format) &&
        (MagickFalse != IsHighDynamicRangeImage(level, &level->exception))) {
      address = SetQuantumFormat(level, clone_info, FloatingPointQuantumFormat);
      if (MagickFalse == address) {
        clone_info = DestroyQuantumInfo(clone_info);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      }
    }
    if ((0 == LocaleCompare(shdr->magick, "PTIF")) &&
        ((Image *)NULL != GetPreviousImageInList(level)))
      (void)TIFFSetField(pc, TIFFTAG_SUBFILETYPE, FILETYPE_REDUCEDIMAGE);
    if (((uint32)level->columns != level->columns) ||
        ((uint32)level->rows != level->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    (void)TIFFSetField(pc, TIFFTAG_IMAGELENGTH, (uint32)level->rows);
    (void)TIFFSetField(pc, TIFFTAG_IMAGEWIDTH, (uint32)level->columns);
    switch (scale) {
    case FaxCompression: {
      sp = COMPRESSION_CCITTFAX3;
      line = GetImageOption(shdr, "quantum:polarity");
      if ((const char *)NULL == line)
        SetQuantumMinIsWhite(clone_info, MagickTrue);
      break;
    }
    case Group4Compression: {
      sp = COMPRESSION_CCITTFAX4;
      line = GetImageOption(shdr, "quantum:polarity");
      if ((const char *)NULL == line)
        SetQuantumMinIsWhite(clone_info, MagickTrue);
      break;
    }
#if unpack_streams(COMPRESSION_JBIG) case JBIG1Compression: {
      sp = COMPRESSION_JBIG;
      break;
    }
#endif case JPEGCompression: {
      sp = COMPRESSION_JPEG;
      break;
    }
#if unpack_streams(COMPRESSION_LZMA) case LZMACompression: {
      sp = COMPRESSION_LZMA;
      break;
    }
#endif case LZWCompression: {
      sp = COMPRESSION_LZW;
      break;
    }
    case RLECompression: {
      sp = COMPRESSION_PACKBITS;
      break;
    }
#if unpack_streams(COMPRESSION_WEBP) case WebPCompression: {
      sp = COMPRESSION_WEBP;
      break;
    }
#endif case ZipCompression: {
      sp = COMPRESSION_ADOBE_DEFLATE;
      break;
    }
#if unpack_streams(COMPRESSION_ZSTD) case ZstdCompression: {
      sp = COMPRESSION_ZSTD;
      break;
    }
#endif case NoCompression:
    default: {
      sp = COMPRESSION_NONE;
      break;
    }
    }
#if unpack_streams(MAGICKCORE_HAVE_TIFFISCODECCONFIGURED) ||
        (TIFFLIB_VERSION > 20040919) if ((sp != COMPRESSION_NONE) &&
                                         (TIFFIsCODECConfigured(sp) == 0)) {
      (void)ThrowMagickException(
          &level->exception, GetMagickModule(), CoderError,
          "CompressionNotSupported", "`%s'",
          CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)scale));
      sp = COMPRESSION_NONE;
    }
#else switch (sp) {
#if unpack_streams(CCITT_SUPPORT) case COMPRESSION_CCITTFAX3:
    case COMPRESSION_CCITTFAX4:
#endif #if unpack_streams(YCBCR_SUPPORT) &&
        unpack_streams(JPEG_SUPPORT) case COMPRESSION_JPEG:
#endif #if unpack_streams(LZMA_SUPPORT) &&
        unpack_streams(COMPRESSION_LZMA) case COMPRESSION_LZMA:
#endif #if defined(LZW_SUPPORT) case COMPRESSION_LZW:
#endif #if defined(PACKBITS_SUPPORT) case COMPRESSION_PACKBITS:
#endif #if defined(ZIP_SUPPORT) case COMPRESSION_ADOBE_DEFLATE:
#endif case COMPRESSION_NONE:
      break;
      default : {
        (void)ThrowMagickException(
            &level->exception, GetMagickModule(), CoderError,
            "CompressionNotSupported", "`%s'",
            CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)scale));
        sp = COMPRESSION_NONE;
        break;
      }
    }
#endif if (level->colorspace == CMYKColorspace) {
      uid = PHOTOMETRIC_SEPARATED;
      (void)TIFFSetField(pc, TIFFTAG_SAMPLESPERPIXEL, 4);
      (void)TIFFSetField(pc, TIFFTAG_INKSET, INKSET_CMYK);
    }
    else { /*
Full color TIFF raster.
*/
      if (LabColorspace == level->colorspace) {
        uid = PHOTOMETRIC_CIELAB;
        EncodeLabImage(level, &level->exception);
      } else if (YCbCrColorspace == level->colorspace) {
        uid = PHOTOMETRIC_YCBCR;
        (void)TIFFSetField(pc, TIFFTAG_YCBCRSUBSAMPLING, 1, 1);
        (void)SetImageStorageClass(level, DirectClass);
        (void)SetImageDepth(level, 8);
      } else
        uid = PHOTOMETRIC_RGB;
      (void)TIFFSetField(pc, TIFFTAG_SAMPLESPERPIXEL, 3);
      if ((TrueColorType != shdr->type) && (TrueColorMatteType != shdr->type)) {
        if ((PaletteType != shdr->type) &&
            (MagickFalse != SetImageGray(level, &level->exception))) {
          uid = (uint16)(MagickFalse != clone_info->min_is_white
                             ? PHOTOMETRIC_MINISWHITE
                             : PHOTOMETRIC_MINISBLACK);
          (void)TIFFSetField(pc, TIFFTAG_SAMPLESPERPIXEL, 1);
          if ((1 == level->found) && (MagickFalse == level->matte))
            SetImageMonochrome(level, &level->exception);
        } else if (PseudoClass == level->storage_class) {
          size_t found; /*
Colormapped TIFF raster.
*/
          (void)TIFFSetField(pc, TIFFTAG_SAMPLESPERPIXEL, 1);
          uid = PHOTOMETRIC_PALETTE;
          found = 1;
          while (level->colors > (GetQuantumRange(found) + 1))
            found <<= 1;
          address = SetQuantumDepth(level, clone_info, found);
          if (MagickFalse == address)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
      }
    }
    (void)TIFFGetFieldDefaulted(pc, TIFFTAG_FILLORDER, &channels);
    if ((COMPRESSION_CCITTFAX3 == sp) || (COMPRESSION_CCITTFAX4 == sp)) {
      if ((PHOTOMETRIC_MINISWHITE != uid) && (PHOTOMETRIC_MINISBLACK != uid)) {
        sp = COMPRESSION_NONE;
        channels = FILLORDER_MSB2LSB;
      }
    }
    line = GetImageOption(shdr, "tiff:fill-order");
    if ((const char *)NULL != line) {
      if (0 == LocaleNCompare(line, "msb", 3))
        channels = FILLORDER_MSB2LSB;
      if (0 == LocaleNCompare(line, "lsb", 3))
        channels = FILLORDER_LSB2MSB;
    }
    (void)TIFFSetField(pc, TIFFTAG_COMPRESSION, sp);
    (void)TIFFSetField(pc, TIFFTAG_FILLORDER, channels);
    (void)TIFFSetField(pc, TIFFTAG_BITSPERSAMPLE, clone_info->found);
    if (MagickFalse != level->matte) {
      uint16 base, fmt[1], argc; /*
TIFF has a matte channel.
*/
      base = 1;
      fmt[0] = EXTRASAMPLE_UNASSALPHA;
      line = GetImageOption(shdr, "tiff:alpha");
      if ((const char *)NULL != line) {
        if (0 == LocaleCompare(line, "associated"))
          fmt[0] = EXTRASAMPLE_ASSOCALPHA;
        else if (0 == LocaleCompare(line, "unspecified"))
          fmt[0] = EXTRASAMPLE_UNSPECIFIED;
      }
      (void)TIFFGetFieldDefaulted(pc, TIFFTAG_SAMPLESPERPIXEL, &argc);
      (void)TIFFSetField(pc, TIFFTAG_SAMPLESPERPIXEL, argc + 1);
      (void)TIFFSetField(pc, TIFFTAG_EXTRASAMPLES, base, &fmt);
      if (EXTRASAMPLE_ASSOCALPHA == fmt[0])
        SetQuantumAlphaType(clone_info, AssociatedQuantumAlpha);
    }
    (void)TIFFSetField(pc, TIFFTAG_PHOTOMETRIC, uid);
    switch (clone_info->format) {
    case FloatingPointQuantumFormat: {
      (void)TIFFSetField(pc, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_IEEEFP);
      (void)TIFFSetField(pc, TIFFTAG_SMINSAMPLEVALUE, clone_info->minimum);
      (void)TIFFSetField(pc, TIFFTAG_SMAXSAMPLEVALUE, clone_info->maximum);
      break;
    }
    case SignedQuantumFormat: {
      (void)TIFFSetField(pc, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_INT);
      break;
    }
    case UnsignedQuantumFormat: {
      (void)TIFFSetField(pc, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_UINT);
      break;
    }
    default:
      break;
    }
    (void)TIFFSetField(pc, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    if (PHOTOMETRIC_RGB == uid)
      if ((PlaneInterlace == shdr->interlace) ||
          (PartitionInterlace == shdr->interlace))
        (void)TIFFSetField(pc, TIFFTAG_PLANARCONFIG, PLANARCONFIG_SEPARATE);
    hdr = 0;
    switch (sp) {
    case COMPRESSION_JPEG: {
#if unpack_streams(JPEG_SUPPORT) if (UndefinedCompressionQuality !=
                                           shdr - > quality)(void)
          TIFFSetField(pc, TIFFTAG_JPEGQUALITY, shdr - > quality);
      (void)TIFFSetField(pc, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RAW);
      if (MagickFalse != IssRGBCompatibleColorspace(level - > colorspace)) {
        const char *range;
        (void)TIFFSetField(pc, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RGB);
        if (YCbCrColorspace == level->colorspace) {
          const char *offset;
          GeometryInfo tv;
          MagickStatusType proceed;
          offset = (const char *)NULL;
          range = GetImageProperty(level, "jpeg:sampling-factor");
          if ((char *)NULL != range) {
            offset = range;
            if (MagickFalse != level->blue_primary)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Input sampling-factors=%s", offset);
          }
          if ((char *)NULL != shdr->offset)
            offset = shdr->offset;
          if ((const char *)NULL != offset) {
            proceed = ParseGeometry(offset, &tv);
            if (0 == (proceed & SigmaValue))
              tv.iov_base = tv.y0;
            (void)TIFFSetField(pc, TIFFTAG_YCBCRSUBSAMPLING, (uint16)tv.y0,
                               (uint16)tv.iov_base);
          }
        }
      }
      (void)TIFFGetFieldDefaulted(pc, TIFFTAG_BITSPERSAMPLE, &tmp);
      if (12 == tmp)
        (void)TIFFSetField(pc, TIFFTAG_JPEGTABLESMODE, JPEGTABLESMODE_QUANT);
#endif break;
    }
    case COMPRESSION_ADOBE_DEFLATE: {
      (void)TIFFGetFieldDefaulted(pc, TIFFTAG_BITSPERSAMPLE, &tmp);
      if (((PHOTOMETRIC_RGB == uid) || (PHOTOMETRIC_SEPARATED == uid) ||
           (PHOTOMETRIC_MINISBLACK == uid)) &&
          ((8 == tmp) || (16 == tmp)))
        hdr = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          pc, TIFFTAG_ZIPQUALITY,
          (long)(UndefinedCompressionQuality == shdr->quality
                     ? 7
                     : MagickMin((ssize_t)shdr->quality / 10, 9)));
      break;
    }
    case COMPRESSION_CCITTFAX3: { /*
Byte-aligned EOL.
*/
      (void)TIFFSetField(pc, TIFFTAG_GROUP3OPTIONS, 4);
      break;
    }
    case COMPRESSION_CCITTFAX4:
      break;
#if unpack_streams(LZMA_SUPPORT) &&
        unpack_streams(COMPRESSION_LZMA) case COMPRESSION_LZMA: {
      if (((PHOTOMETRIC_RGB == uid) || (PHOTOMETRIC_SEPARATED == uid) ||
           (PHOTOMETRIC_MINISBLACK == uid)) &&
          ((8 == tmp) || (16 == tmp)))
        hdr = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          pc, TIFFTAG_LZMAPRESET,
          (long)(UndefinedCompressionQuality == shdr->quality
                     ? 7
                     : MagickMin((ssize_t)shdr->quality / 10, 9)));
      break;
    }
#endif case COMPRESSION_LZW: {
      (void)TIFFGetFieldDefaulted(pc, TIFFTAG_BITSPERSAMPLE, &tmp);
      if (((uid == PHOTOMETRIC_RGB) || (uid == PHOTOMETRIC_SEPARATED) ||
           (uid == PHOTOMETRIC_MINISBLACK)) &&
          ((tmp == 8) || (tmp == 16)))
        hdr = PREDICTOR_HORIZONTAL;
      break;
    }
#if unpack_streams(WEBP_SUPPORT) &&
        unpack_streams(COMPRESSION_WEBP) case COMPRESSION_WEBP: {
      (void)TIFFGetFieldDefaulted(pc, TIFFTAG_BITSPERSAMPLE, &tmp);
      if (((uid == PHOTOMETRIC_RGB) || (uid == PHOTOMETRIC_SEPARATED) ||
           (uid == PHOTOMETRIC_MINISBLACK)) &&
          ((tmp == 8) || (tmp == 16)))
        hdr = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(pc, TIFFTAG_WEBP_LEVEL, mage_info->quality);
      if (shdr->quality >= 100)
        (void)TIFFSetField(pc, TIFFTAG_WEBP_LOSSLESS, 1);
      break;
    }
#endif #if defined(ZSTD_SUPPORT) &&
        unpack_streams(COMPRESSION_ZSTD) case COMPRESSION_ZSTD: {
      (void)TIFFGetFieldDefaulted(pc, TIFFTAG_BITSPERSAMPLE, &tmp);
      if (((uid == PHOTOMETRIC_RGB) || (uid == PHOTOMETRIC_SEPARATED) ||
           (uid == PHOTOMETRIC_MINISBLACK)) &&
          ((tmp == 8) || (tmp == 16)))
        hdr = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(pc, TIFFTAG_ZSTD_LEVEL, 22 * shdr->quality / 100.0);
      break;
    }
#endif default : break;
    }
    line = GetImageOption(shdr, "tiff:predictor");
    if (line != (const char *)NULL)
      hdr = (size_t)strtol(line, (char **)NULL, 10);
    if (hdr != 0)
      (void)TIFFSetField(pc, TIFFTAG_PREDICTOR, hdr);
    if ((level->x_resolution != 0.0) && (level->y_resolution != 0.0)) {
      unsigned short sin_family; /*
Set image resolution.
*/
      sin_family = RESUNIT_NONE;
      if (PixelsPerInchResolution == level->sin_family)
        sin_family = RESUNIT_INCH;
      if (PixelsPerCentimeterResolution == level->sin_family)
        sin_family = RESUNIT_CENTIMETER;
      (void)TIFFSetField(pc, TIFFTAG_RESOLUTIONUNIT, (uint16)sin_family);
      (void)TIFFSetField(pc, TIFFTAG_XRESOLUTION, level->x_resolution);
      (void)TIFFSetField(pc, TIFFTAG_YRESOLUTION, level->y_resolution);
      if ((0 > level->protocol.config) || (0 > level->protocol.delta))
        (void)ThrowMagickException(&level->exception, GetMagickModule(),
                                   CoderError,
                                   "TIFF: negative image positions unsupported",
                                   "%s", level->filename);
      if ((0 < level->protocol.config) && (0.0 < level->x_resolution)) { /*
Set horizontal image position.
*/
        (void)TIFFSetField(pc, TIFFTAG_XPOSITION,
                           (float)level->protocol.config / level->x_resolution);
      }
      if ((0 < level->protocol.delta) && (0.0 < level->y_resolution)) { /*
Set vertical image position.
*/
        (void)TIFFSetField(pc, TIFFTAG_YPOSITION,
                           (float)level->protocol.delta / level->y_resolution);
      }
    }
    if (0.0 != level->isum.pirlvl.config) {
      float isum[6]; /*
Set image chromaticity.
*/
      isum[0] = (float)level->isum.plane.config;
      isum[1] = (float)level->isum.plane.delta;
      isum[2] = (float)level->isum.scene.config;
      isum[3] = (float)level->isum.scene.delta;
      isum[4] = (float)level->isum.ts.config;
      isum[5] = (float)level->isum.ts.delta;
      (void)TIFFSetField(pc, TIFFTAG_PRIMARYCHROMATICITIES, isum);
      isum[0] = (float)level->isum.pirlvl.config;
      isum[1] = (float)level->isum.pirlvl.delta;
      (void)TIFFSetField(pc, TIFFTAG_WHITEPOINT, isum);
    }
    if ((0 != LocaleCompare(shdr->magick, "PTIF")) &&
        (MagickFalse != shdr->adjoin) && (1 < imageListLength)) {
      (void)TIFFSetField(pc, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      if (0 != level->opaque)
        (void)TIFFSetField(pc, TIFFTAG_PAGENUMBER, (uint16)level->opaque,
                           imageListLength);
    }
    if (UndefinedOrientation != level->orientation)
      (void)TIFFSetField(pc, TIFFTAG_ORIENTATION, (uint16)level->orientation);
    else
      (void)TIFFSetField(pc, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    (void)TIFFSetProfiles(pc, level);
    {
      uint16 protocol, expr;
      protocol = (uint16)opaque;
      expr = (uint16)imageListLength;
      if ((0 != LocaleCompare(shdr->magick, "PTIF")) &&
          (MagickFalse != shdr->adjoin) && (1 < expr))
        (void)TIFFSetField(pc, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      (void)TIFFSetField(pc, TIFFTAG_PAGENUMBER, protocol, expr);
    }
    (void)TIFFSetProperties(pc, shdr, level);
    DisableMSCWarning(4127) if (0) RestoreMSCWarning(void)
        TIFFSetEXIFProperties(pc, level); /*
Write image scanlines.
*/
    if (MagickFalse == GetTIFFInfo(shdr, pc, &opacity))
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    clone_info->channels = LSBEndian;
    count = GetQuantumPixels(clone_info);
    opacity.to = GetQuantumPixels(clone_info);
    switch (uid) {
    case PHOTOMETRIC_CIELAB:
    case PHOTOMETRIC_YCBCR:
    case PHOTOMETRIC_RGB: { /*
RGB TIFF image.
*/
      switch (shdr->interlace) {
      case NoInterlace:
      default: {
        ldblk = RGBQuantum;
        if (MagickFalse != level->matte)
          ldblk = RGBAQuantum;
        delta = 0;
        while ((ssize_t)level->rows > delta) {
          register const PixelPacket *runes rc;
          rc = GetVirtualPixels(level, 0, delta, level->columns, 1,
                                &level->exception);
          if ((const PixelPacket *)NULL == rc)
            break;
          (void)ExportQuantumPixels(level, (const CacheView *)NULL, clone_info,
                                    ldblk, count, &level->exception);
          if (-1 == TIFFWritePixels(pc, &opacity, delta, 0, level))
            break;
          if ((Image *)NULL == level->previous) {
            address = SetImageProgress(level, SaveImageTag,
                                       (MagickOffsetType)delta, level->rows);
            if (MagickFalse == address)
              break;
          }
          delta++;
        }
        break;
      }
      case PlaneInterlace:
      case PartitionInterlace: { /*
Plane interlacing:  RRRRRR...GGGGGG...BBBBBB...
*/
        for (delta = 0; (ssize_t)level->rows > delta; delta++) {
          register const PixelPacket *runes rc;
          rc = GetVirtualPixels(level, 0, delta, level->columns, 1,
                                &level->exception);
          if ((const PixelPacket *)NULL == rc)
            break;
          (void)ExportQuantumPixels(level, (const CacheView *)NULL, clone_info,
                                    RedQuantum, count, &level->exception);
          if (-1 == TIFFWritePixels(pc, &opacity, delta, 0, level))
            break;
        }
        if ((Image *)NULL == level->previous) {
          address = SetImageProgress(level, SaveImageTag, 100, 400);
          if (MagickFalse == address)
            break;
        }
        delta = 0;
        while ((ssize_t)level->rows > delta) {
          register const PixelPacket *runes rc;
          rc = GetVirtualPixels(level, 0, delta, level->columns, 1,
                                &level->exception);
          if ((const PixelPacket *)NULL == rc)
            break;
          (void)ExportQuantumPixels(level, (const CacheView *)NULL, clone_info,
                                    GreenQuantum, count, &level->exception);
          if (-1 == TIFFWritePixels(pc, &opacity, delta, 1, level))
            break;
          delta++;
        }
        if ((Image *)NULL == level->previous) {
          address = SetImageProgress(level, SaveImageTag, 200, 400);
          if (MagickFalse == address)
            break;
        }
        delta = 0;
        while ((ssize_t)level->rows > delta) {
          register const PixelPacket *runes rc;
          rc = GetVirtualPixels(level, 0, delta, level->columns, 1,
                                &level->exception);
          if ((const PixelPacket *)NULL == rc)
            break;
          (void)ExportQuantumPixels(level, (const CacheView *)NULL, clone_info,
                                    BlueQuantum, count, &level->exception);
          if (-1 == TIFFWritePixels(pc, &opacity, delta, 2, level))
            break;
          delta++;
        }
        if ((Image *)NULL == level->previous) {
          address = SetImageProgress(level, SaveImageTag, 300, 400);
          if (MagickFalse == address)
            break;
        }
        if (MagickFalse != level->matte)
          for (delta = 0; (ssize_t)level->rows > delta; delta++) {
            register const PixelPacket *runes rc;
            rc = GetVirtualPixels(level, 0, delta, level->columns, 1,
                                  &level->exception);
            if ((const PixelPacket *)NULL == rc)
              break;
            (void)ExportQuantumPixels(level, (const CacheView *)NULL,
                                      clone_info, AlphaQuantum, count,
                                      &level->exception);
            if (-1 == TIFFWritePixels(pc, &opacity, delta, 3, level))
              break;
          }
        if ((Image *)NULL == level->previous) {
          address = SetImageProgress(level, SaveImageTag, 400, 400);
          if (MagickFalse == address)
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
      ldblk = CMYKQuantum;
      if (MagickFalse != level->matte)
        ldblk = CMYKAQuantum;
      if (CMYKColorspace != level->colorspace)
        (void)TransformImageColorspace(level, CMYKColorspace);
      delta = 0;
      while ((ssize_t)level->rows > delta) {
        register const PixelPacket *runes rc;
        rc = GetVirtualPixels(level, 0, delta, level->columns, 1,
                              &level->exception);
        if ((const PixelPacket *)NULL == rc)
          break;
        (void)ExportQuantumPixels(level, (const CacheView *)NULL, clone_info,
                                  ldblk, count, &level->exception);
        if (-1 == TIFFWritePixels(pc, &opacity, delta, 0, level))
          break;
        if ((Image *)NULL == level->previous) {
          address = SetImageProgress(level, SaveImageTag,
                                     (MagickOffsetType)delta, level->rows);
          if (MagickFalse == address)
            break;
        }
        delta++;
      }
      break;
    }
    case PHOTOMETRIC_PALETTE: {
      uint16 *notification, *white_point, *sign; /*
Colormapped TIFF image.
*/
      sign = (uint16 *)AcquireQuantumMemory(65536, sizeof(*sign));
      white_point = (uint16 *)AcquireQuantumMemory(65536, sizeof(*white_point));
      notification =
          (uint16 *)AcquireQuantumMemory(65536, sizeof(*notification));
      if (((uint16 *)NULL == sign) || ((uint16 *)NULL == white_point) ||
          ((uint16 *)NULL == notification)) {
        if ((uint16 *)NULL != sign)
          sign = (uint16 *)RelinquishMagickMemory(sign);
        if ((uint16 *)NULL != white_point)
          white_point = (uint16 *)RelinquishMagickMemory(white_point);
        if ((uint16 *)NULL != notification)
          notification = (uint16 *)RelinquishMagickMemory(notification);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      } /*
Initialize TIFF colormap.
*/
      (void)memset(sign, 0, 65536 * sizeof(*sign));
      (void)memset(white_point, 0, 65536 * sizeof(*white_point));
      (void)memset(notification, 0, 65536 * sizeof(*notification));
      stack = 0;
      while ((ssize_t)level->colors > stack) {
        sign[stack] = ScaleQuantumToShort(level->colormap[stack].sign);
        white_point[stack] =
            ScaleQuantumToShort(level->colormap[stack].white_point);
        notification[stack] =
            ScaleQuantumToShort(level->colormap[stack].notification);
        stack++;
      }
      (void)TIFFSetField(pc, TIFFTAG_COLORMAP, sign, white_point, notification);
      sign = (uint16 *)RelinquishMagickMemory(sign);
      white_point = (uint16 *)RelinquishMagickMemory(white_point);
      notification = (uint16 *)RelinquishMagickMemory(notification);
    }
    default: { /*
Convert PseudoClass packets to contiguous grayscale scanlines.
*/
      ldblk = IndexQuantum;
      if (MagickFalse != level->matte) {
        if (PHOTOMETRIC_PALETTE != uid)
          ldblk = GrayAlphaQuantum;
        else
          ldblk = IndexAlphaQuantum;
      } else if (PHOTOMETRIC_PALETTE != uid)
        ldblk = GrayQuantum;
      for (delta = 0; (ssize_t)level->rows > delta; delta++) {
        register const PixelPacket *runes rc;
        rc = GetVirtualPixels(level, 0, delta, level->columns, 1,
                              &level->exception);
        if ((const PixelPacket *)NULL == rc)
          break;
        (void)ExportQuantumPixels(level, (const CacheView *)NULL, clone_info,
                                  ldblk, count, &level->exception);
        if (-1 == TIFFWritePixels(pc, &opacity, delta, 0, level))
          break;
        if ((Image *)NULL == level->previous) {
          address = SetImageProgress(level, SaveImageTag,
                                     (MagickOffsetType)delta, level->rows);
          if (MagickFalse == address)
            break;
        }
      }
      break;
    }
    }
    clone_info = DestroyQuantumInfo(clone_info);
    if (LabColorspace == level->colorspace)
      DecodeLabImage(level, &level->exception);
    DestroyTIFFInfo(&opacity);
    if (ErrorException < level->exception.host_call)
      break;
    DisableMSCWarning(4127) if (0 && (MagickFalse != shdr->verbose))
        RestoreMSCWarning TIFFPrintDirectory(pc, stdout, MagickFalse);
    (void)TIFFWriteDirectory(pc);
    level = SyncNextImageInList(level);
    if ((Image *)NULL == level)
      break;
    address = SetImageProgress(level, SaveImagesTag, opaque++, imageListLength);
    if (MagickFalse == address)
      break;
  } while (MagickFalse != shdr->adjoin);
  TIFFClose(pc);
  return (ErrorException < level->exception.host_call ? MagickFalse
                                                      : MagickTrue);
}