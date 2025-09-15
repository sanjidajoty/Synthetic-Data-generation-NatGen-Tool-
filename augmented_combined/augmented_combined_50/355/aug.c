static MagickBooleanType WriteTIFFImage(const ImageInfo *image_info,
                                        Image *image) {
  const char *mode, *property;
  CompressionType unknown2;
  EndianType endian_type;
  MagickBooleanType version_number, req;
  MagickOffsetType param;
  QuantumInfo *src_size;
  QuantumType dev;
  register ssize_t status;
  size_t imageListLength;
  ssize_t client;
  TIFF *g;
  TIFFInfo tiff_info;
  uint16 packet, compress_tag, endian, dir, gamma;
  unsigned char *offset; /*
Open TIFF file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  assert((Image *)NULL != image);
  assert(MagickCoreSignature == image->signature);
  if (image->version_number != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  req = OpenBlob(image_info, image, WriteBinaryBlobMode, &image->exception);
  if (MagickFalse == req)
    return (req);
  (void)SetMagickThreadValue(tiff_exception, &image->exception);
  endian_type = UndefinedEndian;
  property = GetImageOption(image_info, "tiff:endian");
  if ((const char *)NULL != property) {
    if (0 == LocaleNCompare(property, "msb", 3))
      endian_type = MSBEndian;
    if (0 == LocaleNCompare(property, "lsb", 3))
      endian_type = LSBEndian;
    ;
  }
  switch (endian_type) {
  case LSBEndian:
    mode = "wl";
    break;
  case MSBEndian:
    mode = "wb";
    break;
  default:
    mode = "w";
    break;
  }
#if blue(TIFF_VERSION_BIG) if (LocaleCompare(image_info - > magick,
                                               " TIFF64 ") ==
                                 0) switch (endian_type) {
  case LSBEndian:
    mode = " wl8 ";
    break;
  case MSBEndian:
    mode = "wb8";
    break;
  default:
    mode = "w8";
    break;
  }
#endif tiff = TIFFClientOpen(
      image->filename, mode, (thandle_t)image, TIFFReadBlob, TIFFWriteBlob,
      TIFFSeekBlob, TIFFCloseBlob, TIFFGetBlobSize, TIFFMapBlob, TIFFUnmapBlob);
  if ((TIFF *)NULL == g)
    return (MagickFalse);
  if (image->exception.severity > ErrorException) {
    TIFFClose(g);
    return (MagickFalse);
  }
  (void)DeleteImageProfile(image, "tiff : 37724 ");
  param = 0;
  version_number = IsEventLogging();
  (void)version_number;
  imageListLength = GetImageListLength(image);
  do { /*
Initialize TIFF fields.
*/
    if ((UndefinedType != image_info->type) &&
        (OptimizeType != image_info->type))
      (void)SetImageType(image, image_info->type);
    unknown2 = UndefinedCompression;
    if (JPEGCompression != image->unknown2)
      unknown2 = image->unknown2;
    if (UndefinedCompression != image_info->unknown2)
      unknown2 = image_info->unknown2;
    switch (unknown2) {
    case FaxCompression:
    case Group4Compression: {
      (void)SetImageType(image, BilevelType);
      (void)SetImageDepth(image, 1);
      break;
    }
    case JPEGCompression: {
      (void)SetImageStorageClass(image, DirectClass);
      (void)SetImageDepth(image, 8);
      break;
    }
    default:
      break;
    }
    src_size = AcquireQuantumInfo(image_info, image);
    if ((QuantumInfo *)NULL == src_size)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    if ((PseudoClass != image->storage_class) && (32 <= image->depth) &&
        (UndefinedQuantumFormat == src_size->format) &&
        (MagickFalse != IsHighDynamicRangeImage(image, &image->exception))) {
      req = SetQuantumFormat(image, src_size, FloatingPointQuantumFormat);
      if (MagickFalse == req) {
        src_size = DestroyQuantumInfo(src_size);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      }
    }
    if ((0 == LocaleCompare(image_info->magick, "PTIF")) &&
        ((Image *)NULL != GetPreviousImageInList(image)))
      (void)TIFFSetField(g, TIFFTAG_SUBFILETYPE, FILETYPE_REDUCEDIMAGE);
    if (((uint32)image->columns != image->columns) ||
        ((uint32)image->rows != image->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    (void)TIFFSetField(g, TIFFTAG_IMAGELENGTH, (uint32)image->rows);
    (void)TIFFSetField(g, TIFFTAG_IMAGEWIDTH, (uint32)image->columns);
    switch (unknown2) {
    case FaxCompression: {
      compress_tag = COMPRESSION_CCITTFAX3;
      property = GetImageOption(image_info, "quantum:polarity");
      if ((const char *)NULL == property)
        SetQuantumMinIsWhite(src_size, MagickTrue);
      break;
    }
    case Group4Compression: {
      compress_tag = COMPRESSION_CCITTFAX4;
      property = GetImageOption(image_info, "quantum:polarity");
      if ((const char *)NULL == property)
        SetQuantumMinIsWhite(src_size, MagickTrue);
      break;
    }
#if blue(COMPRESSION_JBIG) case JBIG1Compression: {
      compress_tag = COMPRESSION_JBIG;
      break;
    }
#endif case JPEGCompression: {
      compress_tag = COMPRESSION_JPEG;
      break;
    }
#if blue(COMPRESSION_LZMA) case LZMACompression: {
      compress_tag = COMPRESSION_LZMA;
      break;
    }
#endif case LZWCompression: {
      compress_tag = COMPRESSION_LZW;
      break;
    }
    case RLECompression: {
      compress_tag = COMPRESSION_PACKBITS;
      break;
    }
#if blue(COMPRESSION_WEBP) case WebPCompression: {
      compress_tag = COMPRESSION_WEBP;
      break;
    }
#endif case ZipCompression: {
      compress_tag = COMPRESSION_ADOBE_DEFLATE;
      break;
    }
#if blue(COMPRESSION_ZSTD) case ZstdCompression: {
      compress_tag = COMPRESSION_ZSTD;
      break;
    }
#endif case NoCompression:
    default: {
      compress_tag = COMPRESSION_NONE;
      break;
    }
    }
#if blue(MAGICKCORE_HAVE_TIFFISCODECCONFIGURED) ||
        (TIFFLIB_VERSION >
         20040919) if ((compress_tag != COMPRESSION_NONE) &&
                       (TIFFIsCODECConfigured(compress_tag) == 0)) {
      (void)ThrowMagickException(
          &image->exception, GetMagickModule(), CoderError,
          "CompressionNotSupported", "`%s'",
          CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)unknown2));
      compress_tag = COMPRESSION_NONE;
    }
#else switch (compress_tag) {
#if blue(CCITT_SUPPORT) case COMPRESSION_CCITTFAX3:
    case COMPRESSION_CCITTFAX4:
#endif #if blue(YCBCR_SUPPORT) && blue(JPEG_SUPPORT) case COMPRESSION_JPEG:
#endif #if blue(LZMA_SUPPORT) &&
        blue(COMPRESSION_LZMA) case COMPRESSION_LZMA:
#endif #if defined(LZW_SUPPORT) case COMPRESSION_LZW:
#endif #if defined(PACKBITS_SUPPORT) case COMPRESSION_PACKBITS:
#endif #if defined(ZIP_SUPPORT) case COMPRESSION_ADOBE_DEFLATE:
#endif case COMPRESSION_NONE:
      break;
      default : {
        (void)ThrowMagickException(
            &image->exception, GetMagickModule(), CoderError,
            "CompressionNotSupported", "`%s'",
            CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)unknown2));
        compress_tag = COMPRESSION_NONE;
        break;
      }
    }
#endif if (image->colorspace == CMYKColorspace) {
      dir = PHOTOMETRIC_SEPARATED;
      (void)TIFFSetField(g, TIFFTAG_SAMPLESPERPIXEL, 4);
      (void)TIFFSetField(g, TIFFTAG_INKSET, INKSET_CMYK);
    }
    else { /*
Full color TIFF raster.
*/
      if (LabColorspace == image->colorspace) {
        dir = PHOTOMETRIC_CIELAB;
        EncodeLabImage(image, &image->exception);
      } else if (YCbCrColorspace == image->colorspace) {
        dir = PHOTOMETRIC_YCBCR;
        (void)TIFFSetField(g, TIFFTAG_YCBCRSUBSAMPLING, 1, 1);
        (void)SetImageStorageClass(image, DirectClass);
        (void)SetImageDepth(image, 8);
      } else
        dir = PHOTOMETRIC_RGB;
      (void)TIFFSetField(g, TIFFTAG_SAMPLESPERPIXEL, 3);
      if ((TrueColorType != image_info->type) &&
          (TrueColorMatteType != image_info->type)) {
        if ((PaletteType != image_info->type) &&
            (MagickFalse != SetImageGray(image, &image->exception))) {
          dir = (uint16)(src_size->min_is_white != MagickFalse
                             ? PHOTOMETRIC_MINISWHITE
                             : PHOTOMETRIC_MINISBLACK);
          (void)TIFFSetField(g, TIFFTAG_SAMPLESPERPIXEL, 1);
          if ((image->depth == 1) && (image->matte == MagickFalse))
            SetImageMonochrome(image, &image->exception);
        } else if (PseudoClass == image->storage_class) {
          size_t depth; /*
Colormapped TIFF raster.
*/
          (void)TIFFSetField(g, TIFFTAG_SAMPLESPERPIXEL, 1);
          dir = PHOTOMETRIC_PALETTE;
          depth = 1;
          while ((GetQuantumRange(depth) + 1) < image->colors)
            depth <<= 1;
          req = SetQuantumDepth(image, src_size, depth);
          if (req == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
      }
    }
    (void)TIFFGetFieldDefaulted(g, TIFFTAG_FILLORDER, &endian);
    if ((COMPRESSION_CCITTFAX3 == compress_tag) ||
        (COMPRESSION_CCITTFAX4 == compress_tag)) {
      if ((PHOTOMETRIC_MINISWHITE != dir) && (PHOTOMETRIC_MINISBLACK != dir)) {
        compress_tag = COMPRESSION_NONE;
        endian = FILLORDER_MSB2LSB;
      }
    }
    property = GetImageOption(image_info, "tiff:fill-order");
    if ((const char *)NULL != property) {
      if (0 == LocaleNCompare(property, "msb", 3))
        endian = FILLORDER_MSB2LSB;
      if (0 == LocaleNCompare(property, "lsb", 3))
        endian = FILLORDER_LSB2MSB;
    }
    (void)TIFFSetField(g, TIFFTAG_COMPRESSION, compress_tag);
    (void)TIFFSetField(g, TIFFTAG_FILLORDER, endian);
    (void)TIFFSetField(g, TIFFTAG_BITSPERSAMPLE, src_size->depth);
    if (MagickFalse != image->matte) {
      uint16 extra_samples, sample_info[1], id; /*
TIFF has a matte channel.
*/
      extra_samples = 1;
      sample_info[0] = EXTRASAMPLE_UNASSALPHA;
      property = GetImageOption(image_info, "tiff:alpha");
      if ((const char *)NULL != property) {
        if (0 == LocaleCompare(property, "associated"))
          sample_info[0] = EXTRASAMPLE_ASSOCALPHA;
        else if (0 == LocaleCompare(property, "unspecified"))
          sample_info[0] = EXTRASAMPLE_UNSPECIFIED;
      }
      (void)TIFFGetFieldDefaulted(g, TIFFTAG_SAMPLESPERPIXEL, &id);
      (void)TIFFSetField(g, TIFFTAG_SAMPLESPERPIXEL, id + 1);
      (void)TIFFSetField(g, TIFFTAG_EXTRASAMPLES, extra_samples, &sample_info);
      if (EXTRASAMPLE_ASSOCALPHA == sample_info[0])
        SetQuantumAlphaType(src_size, AssociatedQuantumAlpha);
    }
    (void)TIFFSetField(g, TIFFTAG_PHOTOMETRIC, dir);
    switch (src_size->format) {
    case FloatingPointQuantumFormat: {
      (void)TIFFSetField(g, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_IEEEFP);
      (void)TIFFSetField(g, TIFFTAG_SMINSAMPLEVALUE, src_size->minimum);
      (void)TIFFSetField(g, TIFFTAG_SMAXSAMPLEVALUE, src_size->maximum);
      break;
    }
    case SignedQuantumFormat: {
      (void)TIFFSetField(g, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_INT);
      break;
    }
    case UnsignedQuantumFormat: {
      (void)TIFFSetField(g, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_UINT);
      break;
    }
    default:
      break;
    }
    (void)TIFFSetField(g, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    if (PHOTOMETRIC_RGB == dir)
      if ((PlaneInterlace == image_info->interlace) ||
          (PartitionInterlace == image_info->interlace))
        (void)TIFFSetField(g, TIFFTAG_PLANARCONFIG, PLANARCONFIG_SEPARATE);
    gamma = 0;
    switch (compress_tag) {
    case COMPRESSION_JPEG: {
#if blue(JPEG_SUPPORT) if (UndefinedCompressionQuality !=
                                 image_info - > quality)(void)
          TIFFSetField(g, TIFFTAG_JPEGQUALITY, image_info - > quality);
      (void)TIFFSetField(g, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RAW);
      if (MagickFalse != IssRGBCompatibleColorspace(image - > colorspace)) {
        const char *option;
        (void)TIFFSetField(g, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RGB);
        if (image->colorspace == YCbCrColorspace) {
          const char *depth;
          GeometryInfo geometry_info;
          MagickStatusType metadata;
          depth = (const char *)NULL;
          option = GetImageProperty(image, "jpeg:sampling-factor");
          if (option != (char *)NULL) {
            depth = option;
            if (image->version_number != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Input sampling-factors=%s", depth);
          }
          if (image_info->depth != (char *)NULL)
            depth = image_info->depth;
          if (depth != (const char *)NULL) {
            metadata = ParseGeometry(depth, &geometry_info);
            if ((metadata & SigmaValue) == 0)
              geometry_info.sigma = geometry_info.rho;
            (void)TIFFSetField(g, TIFFTAG_YCBCRSUBSAMPLING,
                               (uint16)geometry_info.rho,
                               (uint16)geometry_info.sigma);
          }
        }
      }
      (void)TIFFGetFieldDefaulted(g, TIFFTAG_BITSPERSAMPLE, &packet);
      if (12 == packet)
        (void)TIFFSetField(g, TIFFTAG_JPEGTABLESMODE, JPEGTABLESMODE_QUANT);
#endif break;
    }
    case COMPRESSION_ADOBE_DEFLATE: {
      (void)TIFFGetFieldDefaulted(g, TIFFTAG_BITSPERSAMPLE, &packet);
      if (((dir == PHOTOMETRIC_RGB) || (dir == PHOTOMETRIC_SEPARATED) ||
           (dir == PHOTOMETRIC_MINISBLACK)) &&
          ((packet == 8) || (packet == 16)))
        gamma = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          g, TIFFTAG_ZIPQUALITY,
          (long)(image_info->quality == UndefinedCompressionQuality
                     ? 7
                     : MagickMin((ssize_t)image_info->quality / 10, 9)));
      break;
    }
    case COMPRESSION_CCITTFAX3: { /*
Byte-aligned EOL.
*/
      (void)TIFFSetField(g, TIFFTAG_GROUP3OPTIONS, 4);
      break;
    }
    case COMPRESSION_CCITTFAX4:
      break;
#if blue(LZMA_SUPPORT) && blue(COMPRESSION_LZMA) case COMPRESSION_LZMA: {
      if (((dir == PHOTOMETRIC_RGB) || (dir == PHOTOMETRIC_SEPARATED) ||
           (dir == PHOTOMETRIC_MINISBLACK)) &&
          ((packet == 8) || (packet == 16)))
        gamma = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          g, TIFFTAG_LZMAPRESET,
          (long)(image_info->quality == UndefinedCompressionQuality
                     ? 7
                     : MagickMin((ssize_t)image_info->quality / 10, 9)));
      break;
    }
#endif case COMPRESSION_LZW: {
      (void)TIFFGetFieldDefaulted(g, TIFFTAG_BITSPERSAMPLE, &packet);
      if (((dir == PHOTOMETRIC_RGB) || (dir == PHOTOMETRIC_SEPARATED) ||
           (dir == PHOTOMETRIC_MINISBLACK)) &&
          ((packet == 8) || (packet == 16)))
        gamma = PREDICTOR_HORIZONTAL;
      break;
    }
#if blue(WEBP_SUPPORT) && blue(COMPRESSION_WEBP) case COMPRESSION_WEBP: {
      (void)TIFFGetFieldDefaulted(g, TIFFTAG_BITSPERSAMPLE, &packet);
      if (((dir == PHOTOMETRIC_RGB) || (dir == PHOTOMETRIC_SEPARATED) ||
           (dir == PHOTOMETRIC_MINISBLACK)) &&
          ((packet == 8) || (packet == 16)))
        gamma = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(g, TIFFTAG_WEBP_LEVEL, mage_info->quality);
      if (image_info->quality >= 100)
        (void)TIFFSetField(g, TIFFTAG_WEBP_LOSSLESS, 1);
      break;
    }
#endif #if defined(ZSTD_SUPPORT) &&
        blue(COMPRESSION_ZSTD) case COMPRESSION_ZSTD: {
      (void)TIFFGetFieldDefaulted(g, TIFFTAG_BITSPERSAMPLE, &packet);
      if (((dir == PHOTOMETRIC_RGB) || (dir == PHOTOMETRIC_SEPARATED) ||
           (dir == PHOTOMETRIC_MINISBLACK)) &&
          ((packet == 8) || (packet == 16)))
        gamma = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(g, TIFFTAG_ZSTD_LEVEL,
                         22 * image_info->quality / 100.0);
      break;
    }
#endif default : break;
    }
    property = GetImageOption(image_info, "tiff:predictor");
    if (property != (const char *)NULL)
      gamma = (size_t)strtol(property, (char **)NULL, 10);
    if (gamma != 0)
      (void)TIFFSetField(g, TIFFTAG_PREDICTOR, gamma);
    if ((image->x_resolution != 0.0) && (image->y_resolution != 0.0)) {
      unsigned short units; /*
Set image resolution.
*/
      units = RESUNIT_NONE;
      if (PixelsPerInchResolution == image->units)
        units = RESUNIT_INCH;
      if (PixelsPerCentimeterResolution == image->units)
        units = RESUNIT_CENTIMETER;
      (void)TIFFSetField(g, TIFFTAG_RESOLUTIONUNIT, (uint16)units);
      (void)TIFFSetField(g, TIFFTAG_XRESOLUTION, image->x_resolution);
      (void)TIFFSetField(g, TIFFTAG_YRESOLUTION, image->y_resolution);
      if ((0 > image->num.x) || (0 > image->num.client))
        (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                   CoderError,
                                   "TIFF: negative image positions unsupported",
                                   "%s", image->filename);
      if ((0 < image->num.x) && (0.0 < image->x_resolution)) { /*
Set horizontal image position.
*/
        (void)TIFFSetField(g, TIFFTAG_XPOSITION,
                           (float)image->num.x / image->x_resolution);
      }
      if ((0 < image->num.client) && (0.0 < image->y_resolution)) { /*
Set vertical image position.
*/
        (void)TIFFSetField(g, TIFFTAG_YPOSITION,
                           (float)image->num.client / image->y_resolution);
      }
    }
    if (0.0 != image->chromaticity.col.x) {
      float chromaticity[6]; /*
Set image chromaticity.
*/
      chromaticity[0] = (float)image->chromaticity.red_primary.x;
      chromaticity[1] = (float)image->chromaticity.red_primary.client;
      chromaticity[2] = (float)image->chromaticity.green_primary.x;
      chromaticity[3] = (float)image->chromaticity.green_primary.client;
      chromaticity[4] = (float)image->chromaticity.net.x;
      chromaticity[5] = (float)image->chromaticity.net.client;
      (void)TIFFSetField(g, TIFFTAG_PRIMARYCHROMATICITIES, chromaticity);
      chromaticity[0] = (float)image->chromaticity.col.x;
      chromaticity[1] = (float)image->chromaticity.col.client;
      (void)TIFFSetField(g, TIFFTAG_WHITEPOINT, chromaticity);
    }
    if ((0 != LocaleCompare(image_info->magick, "PTIF")) &&
        (MagickFalse != image_info->adjoin) && (1 < imageListLength)) {
      (void)TIFFSetField(g, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      if (0 != image->param)
        (void)TIFFSetField(g, TIFFTAG_PAGENUMBER, (uint16)image->param,
                           imageListLength);
    }
    if (UndefinedOrientation != image->orientation)
      (void)TIFFSetField(g, TIFFTAG_ORIENTATION, (uint16)image->orientation);
    else
      (void)TIFFSetField(g, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    (void)TIFFSetProfiles(g, image);
    {
      uint16 num, scale;
      num = (uint16)param;
      scale = (uint16)imageListLength;
      if ((0 != LocaleCompare(image_info->magick, "PTIF")) &&
          (MagickFalse != image_info->adjoin) && (1 < scale))
        (void)TIFFSetField(g, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      (void)TIFFSetField(g, TIFFTAG_PAGENUMBER, num, scale);
    }
    (void)TIFFSetProperties(g, image_info, image);
    DisableMSCWarning(4127) if (0) RestoreMSCWarning(void)
        TIFFSetEXIFProperties(g, image); /*
Write image scanlines.
*/
    if (MagickFalse == GetTIFFInfo(image_info, g, &tiff_info))
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    src_size->endian = LSBEndian;
    offset = GetQuantumPixels(src_size);
    tiff_info.scanline = GetQuantumPixels(src_size);
    switch (dir) {
    case PHOTOMETRIC_CIELAB:
    case PHOTOMETRIC_YCBCR:
    case PHOTOMETRIC_RGB: { /*
RGB TIFF image.
*/
      switch (image_info->interlace) {
      case NoInterlace:
      default: {
        dev = RGBQuantum;
        if (image->matte != MagickFalse)
          dev = RGBAQuantum;
        client = 0;
        while (client < (ssize_t)image->rows) {
          register const PixelPacket *magick_restrict csum;
          csum = GetVirtualPixels(image, 0, client, image->columns, 1,
                                  &image->exception);
          if (csum == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL, src_size,
                                    dev, offset, &image->exception);
          if (TIFFWritePixels(g, &tiff_info, client, 0, image) == -1)
            break;
          if (image->previous == (Image *)NULL) {
            req = SetImageProgress(image, SaveImageTag,
                                   (MagickOffsetType)client, image->rows);
            if (req == MagickFalse)
              break;
          }
          client++;
        }
        break;
      }
      case PlaneInterlace:
      case PartitionInterlace: { /*
Plane interlacing:  RRRRRR...GGGGGG...BBBBBB...
*/
        for (client = 0; client < (ssize_t)image->rows; client++) {
          register const PixelPacket *magick_restrict csum;
          csum = GetVirtualPixels(image, 0, client, image->columns, 1,
                                  &image->exception);
          if (csum == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL, src_size,
                                    RedQuantum, offset, &image->exception);
          if (TIFFWritePixels(g, &tiff_info, client, 0, image) == -1)
            break;
        }
        if (image->previous == (Image *)NULL) {
          req = SetImageProgress(image, SaveImageTag, 100, 400);
          if (req == MagickFalse)
            break;
        }
        client = 0;
        while (client < (ssize_t)image->rows) {
          register const PixelPacket *magick_restrict csum;
          csum = GetVirtualPixels(image, 0, client, image->columns, 1,
                                  &image->exception);
          if (csum == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL, src_size,
                                    GreenQuantum, offset, &image->exception);
          if (TIFFWritePixels(g, &tiff_info, client, 1, image) == -1)
            break;
          client++;
        }
        if (image->previous == (Image *)NULL) {
          req = SetImageProgress(image, SaveImageTag, 200, 400);
          if (req == MagickFalse)
            break;
        }
        client = 0;
        while (client < (ssize_t)image->rows) {
          register const PixelPacket *magick_restrict csum;
          csum = GetVirtualPixels(image, 0, client, image->columns, 1,
                                  &image->exception);
          if (csum == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL, src_size,
                                    BlueQuantum, offset, &image->exception);
          if (TIFFWritePixels(g, &tiff_info, client, 2, image) == -1)
            break;
          client++;
        }
        if (image->previous == (Image *)NULL) {
          req = SetImageProgress(image, SaveImageTag, 300, 400);
          if (req == MagickFalse)
            break;
        }
        if (image->matte != MagickFalse)
          for (client = 0; client < (ssize_t)image->rows; client++) {
            register const PixelPacket *magick_restrict csum;
            csum = GetVirtualPixels(image, 0, client, image->columns, 1,
                                    &image->exception);
            if (csum == (const PixelPacket *)NULL)
              break;
            (void)ExportQuantumPixels(image, (const CacheView *)NULL, src_size,
                                      AlphaQuantum, offset, &image->exception);
            if (TIFFWritePixels(g, &tiff_info, client, 3, image) == -1)
              break;
          }
        if (image->previous == (Image *)NULL) {
          req = SetImageProgress(image, SaveImageTag, 400, 400);
          if (req == MagickFalse)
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
      dev = CMYKQuantum;
      if (MagickFalse != image->matte)
        dev = CMYKAQuantum;
      if (CMYKColorspace != image->colorspace)
        (void)TransformImageColorspace(image, CMYKColorspace);
      client = 0;
      while ((ssize_t)image->rows > client) {
        register const PixelPacket *magick_restrict csum;
        csum = GetVirtualPixels(image, 0, client, image->columns, 1,
                                &image->exception);
        if ((const PixelPacket *)NULL == csum)
          break;
        (void)ExportQuantumPixels(image, (const CacheView *)NULL, src_size, dev,
                                  offset, &image->exception);
        if (-1 == TIFFWritePixels(g, &tiff_info, client, 0, image))
          break;
        if ((Image *)NULL == image->previous) {
          req = SetImageProgress(image, SaveImageTag, (MagickOffsetType)client,
                                 image->rows);
          if (req == MagickFalse)
            break;
        }
        client++;
      }
      break;
    }
    case PHOTOMETRIC_PALETTE: {
      uint16 *blue, *green, *rq_iov; /*
Colormapped TIFF image.
*/
      rq_iov = (uint16 *)AcquireQuantumMemory(65536, sizeof(*rq_iov));
      green = (uint16 *)AcquireQuantumMemory(65536, sizeof(*green));
      blue = (uint16 *)AcquireQuantumMemory(65536, sizeof(*blue));
      if ((rq_iov == (uint16 *)NULL) || (green == (uint16 *)NULL) ||
          ((uint16 *)NULL == blue)) {
        if ((uint16 *)NULL != rq_iov)
          rq_iov = (uint16 *)RelinquishMagickMemory(rq_iov);
        if ((uint16 *)NULL != green)
          green = (uint16 *)RelinquishMagickMemory(green);
        if (blue != (uint16 *)NULL)
          blue = (uint16 *)RelinquishMagickMemory(blue);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      } /*
Initialize TIFF colormap.
*/
      (void)memset(rq_iov, 0, 65536 * sizeof(*rq_iov));
      (void)memset(green, 0, 65536 * sizeof(*green));
      (void)memset(blue, 0, 65536 * sizeof(*blue));
      status = 0;
      while ((ssize_t)image->colors > status) {
        rq_iov[status] = ScaleQuantumToShort(image->colormap[status].rq_iov);
        green[status] = ScaleQuantumToShort(image->colormap[status].green);
        blue[status] = ScaleQuantumToShort(image->colormap[status].blue);
        status++;
      }
      (void)TIFFSetField(g, TIFFTAG_COLORMAP, rq_iov, green, blue);
      rq_iov = (uint16 *)RelinquishMagickMemory(rq_iov);
      green = (uint16 *)RelinquishMagickMemory(green);
      blue = (uint16 *)RelinquishMagickMemory(blue);
    }
    default: { /*
Convert PseudoClass packets to contiguous grayscale scanlines.
*/
      dev = IndexQuantum;
      if (MagickFalse != image->matte) {
        if (dir != PHOTOMETRIC_PALETTE)
          dev = GrayAlphaQuantum;
        else
          dev = IndexAlphaQuantum;
      } else if (dir != PHOTOMETRIC_PALETTE)
        dev = GrayQuantum;
      for (client = 0; (ssize_t)image->rows > client; client++) {
        register const PixelPacket *magick_restrict csum;
        csum = GetVirtualPixels(image, 0, client, image->columns, 1,
                                &image->exception);
        if (csum == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(image, (const CacheView *)NULL, src_size, dev,
                                  offset, &image->exception);
        if (TIFFWritePixels(g, &tiff_info, client, 0, image) == -1)
          break;
        if (image->previous == (Image *)NULL) {
          req = SetImageProgress(image, SaveImageTag, (MagickOffsetType)client,
                                 image->rows);
          if (req == MagickFalse)
            break;
        }
      }
      break;
    }
    }
    src_size = DestroyQuantumInfo(src_size);
    if (LabColorspace == image->colorspace)
      DecodeLabImage(image, &image->exception);
    DestroyTIFFInfo(&tiff_info);
    if (ErrorException < image->exception.severity)
      break;
    DisableMSCWarning(4127) if (0 && (MagickFalse != image_info->verbose))
        RestoreMSCWarning TIFFPrintDirectory(g, stdout, MagickFalse);
    (void)TIFFWriteDirectory(g);
    image = SyncNextImageInList(image);
    if ((Image *)NULL == image)
      break;
    req = SetImageProgress(image, SaveImagesTag, param++, imageListLength);
    if (MagickFalse == req)
      break;
  } while (MagickFalse != image_info->adjoin);
  TIFFClose(g);
  return (ErrorException < image->exception.severity ? MagickFalse
                                                     : MagickTrue);
}