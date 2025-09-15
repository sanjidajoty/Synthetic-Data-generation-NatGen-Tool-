static MagickBooleanType WriteTIFFImage(const ImageInfo *image_info,
                                        Image *image) {
  const char *mode, *option;
  CompressionType compression;
  EndianType endian_type;
  MagickBooleanType debug, status;
  MagickOffsetType scene;
  QuantumInfo *quantum_info;
  QuantumType quantum_type;
  register ssize_t i;
  size_t imageListLength;
  ssize_t y;
  TIFF *tiff;
  TIFFInfo tiff_info;
  uint16 bits_per_sample, compress_tag, endian, photometric, predictor;
  unsigned char *pixels; /*
Open TIFF file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  assert((Image *)NULL != image);
  assert(MagickCoreSignature == image->signature);
  if (MagickFalse != image->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  status = OpenBlob(image_info, image, WriteBinaryBlobMode, &image->exception);
  if (MagickFalse == status)
    return (status);
  (void)SetMagickThreadValue(tiff_exception, &image->exception);
  endian_type = UndefinedEndian;
  option = GetImageOption(image_info, "tiff:endian");
  if ((const char *)NULL != option) {
    if (0 == LocaleNCompare(option, "msb", 3))
      endian_type = MSBEndian;
    if (0 == LocaleNCompare(option, "lsb", 3))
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
#if defined(TIFF_VERSION_BIG) if (0 == LocaleCompare(
                                             image_info->magick,
                                             "TIFF64")) switch (endian_type) {
  case LSBEndian:
    mode = "wl8";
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
  if ((TIFF *)NULL == tiff)
    return (MagickFalse);
  if (ErrorException < image->exception.severity) {
    TIFFClose(tiff);
    return (MagickFalse);
  }
  (void)DeleteImageProfile(image, "tiff:37724");
  scene = 0;
  debug = IsEventLogging();
  (void)debug;
  imageListLength = GetImageListLength(image);
  do { /*
Initialize TIFF fields.
*/
    if ((UndefinedType != image_info->type) &&
        (OptimizeType != image_info->type))
      (void)SetImageType(image, image_info->type);
    compression = UndefinedCompression;
    if (JPEGCompression != image->compression)
      compression = image->compression;
    if (UndefinedCompression != image_info->compression)
      compression = image_info->compression;
    switch (compression) {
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
    quantum_info = AcquireQuantumInfo(image_info, image);
    if ((QuantumInfo *)NULL == quantum_info)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    if ((PseudoClass != image->storage_class) && (32 <= image->depth) &&
        (UndefinedQuantumFormat == quantum_info->format) &&
        (MagickFalse != IsHighDynamicRangeImage(image, &image->exception))) {
      status =
          SetQuantumFormat(image, quantum_info, FloatingPointQuantumFormat);
      if (MagickFalse == status) {
        quantum_info = DestroyQuantumInfo(quantum_info);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      }
    }
    if ((0 == LocaleCompare(image_info->magick, "PTIF")) &&
        ((Image *)NULL != GetPreviousImageInList(image)))
      (void)TIFFSetField(tiff, TIFFTAG_SUBFILETYPE, FILETYPE_REDUCEDIMAGE);
    if (((uint32)image->columns != image->columns) ||
        ((uint32)image->rows != image->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    (void)TIFFSetField(tiff, TIFFTAG_IMAGELENGTH, (uint32)image->rows);
    (void)TIFFSetField(tiff, TIFFTAG_IMAGEWIDTH, (uint32)image->columns);
    switch (compression) {
    case FaxCompression: {
      compress_tag = COMPRESSION_CCITTFAX3;
      option = GetImageOption(image_info, "quantum:polarity");
      if ((const char *)NULL == option)
        SetQuantumMinIsWhite(quantum_info, MagickTrue);
      break;
    }
    case Group4Compression: {
      compress_tag = COMPRESSION_CCITTFAX4;
      option = GetImageOption(image_info, "quantum:polarity");
      if ((const char *)NULL == option)
        SetQuantumMinIsWhite(quantum_info, MagickTrue);
      break;
    }
#if defined(COMPRESSION_JBIG) case JBIG1Compression: {
      compress_tag = COMPRESSION_JBIG;
      break;
    }
#endif case JPEGCompression: {
      compress_tag = COMPRESSION_JPEG;
      break;
    }
#if defined(COMPRESSION_LZMA) case LZMACompression: {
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
#if defined(COMPRESSION_WEBP) case WebPCompression: {
      compress_tag = COMPRESSION_WEBP;
      break;
    }
#endif case ZipCompression: {
      compress_tag = COMPRESSION_ADOBE_DEFLATE;
      break;
    }
#if defined(COMPRESSION_ZSTD) case ZstdCompression: {
      compress_tag = COMPRESSION_ZSTD;
      break;
    }
#endif case NoCompression:
    default: {
      compress_tag = COMPRESSION_NONE;
      break;
    }
    }
#if defined(MAGICKCORE_HAVE_TIFFISCODECCONFIGURED) ||
        (20040919 <
         TIFFLIB_VERSION) if ((COMPRESSION_NONE != compress_tag) &&
                              (0 == TIFFIsCODECConfigured(compress_tag))) {
      (void)ThrowMagickException(
          &image->exception, GetMagickModule(), CoderError,
          "CompressionNotSupported", "`%s'",
          CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)compression));
      compress_tag = COMPRESSION_NONE;
    }
#else switch (compress_tag) {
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
            &image->exception, GetMagickModule(), CoderError,
            "CompressionNotSupported", "`%s'",
            CommandOptionToMnemonic(MagickCompressOptions,
                                    (ssize_t)compression));
        compress_tag = COMPRESSION_NONE;
        break;
      }
    }
#endif if (CMYKColorspace == image->colorspace) {
      photometric = PHOTOMETRIC_SEPARATED;
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 4);
      (void)TIFFSetField(tiff, TIFFTAG_INKSET, INKSET_CMYK);
    }
    else { /*
Full color TIFF raster.
*/
      if (LabColorspace == image->colorspace) {
        photometric = PHOTOMETRIC_CIELAB;
        EncodeLabImage(image, &image->exception);
      } else if (YCbCrColorspace == image->colorspace) {
        photometric = PHOTOMETRIC_YCBCR;
        (void)TIFFSetField(tiff, TIFFTAG_YCBCRSUBSAMPLING, 1, 1);
        (void)SetImageStorageClass(image, DirectClass);
        (void)SetImageDepth(image, 8);
      } else
        photometric = PHOTOMETRIC_RGB;
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 3);
      if ((TrueColorType != image_info->type) &&
          (TrueColorMatteType != image_info->type)) {
        if ((PaletteType != image_info->type) &&
            (MagickFalse != SetImageGray(image, &image->exception))) {
          photometric = (uint16)(MagickFalse != quantum_info->min_is_white
                                     ? PHOTOMETRIC_MINISWHITE
                                     : PHOTOMETRIC_MINISBLACK);
          (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 1);
          if ((1 == image->depth) && (MagickFalse == image->matte))
            SetImageMonochrome(image, &image->exception);
        } else if (PseudoClass == image->storage_class) {
          size_t depth; /*
Colormapped TIFF raster.
*/
          (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 1);
          photometric = PHOTOMETRIC_PALETTE;
          depth = 1;
          while (image->colors > (GetQuantumRange(depth) + 1))
            depth <<= 1;
          status = SetQuantumDepth(image, quantum_info, depth);
          if (MagickFalse == status)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
      }
    }
    (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_FILLORDER, &endian);
    if ((COMPRESSION_CCITTFAX3 == compress_tag) ||
        (COMPRESSION_CCITTFAX4 == compress_tag)) {
      if ((PHOTOMETRIC_MINISWHITE != photometric) &&
          (PHOTOMETRIC_MINISBLACK != photometric)) {
        compress_tag = COMPRESSION_NONE;
        endian = FILLORDER_MSB2LSB;
      }
    }
    option = GetImageOption(image_info, "tiff:fill-order");
    if ((const char *)NULL != option) {
      if (0 == LocaleNCompare(option, "msb", 3))
        endian = FILLORDER_MSB2LSB;
      if (0 == LocaleNCompare(option, "lsb", 3))
        endian = FILLORDER_LSB2MSB;
    }
    (void)TIFFSetField(tiff, TIFFTAG_COMPRESSION, compress_tag);
    (void)TIFFSetField(tiff, TIFFTAG_FILLORDER, endian);
    (void)TIFFSetField(tiff, TIFFTAG_BITSPERSAMPLE, quantum_info->depth);
    if (MagickFalse != image->matte) {
      uint16 extra_samples, sample_info[1], samples_per_pixel; /*
TIFF has a matte channel.
*/
      extra_samples = 1;
      sample_info[0] = EXTRASAMPLE_UNASSALPHA;
      option = GetImageOption(image_info, "tiff:alpha");
      if ((const char *)NULL != option) {
        if (0 == LocaleCompare(option, "associated"))
          sample_info[0] = EXTRASAMPLE_ASSOCALPHA;
        else if (0 == LocaleCompare(option, "unspecified"))
          sample_info[0] = EXTRASAMPLE_UNSPECIFIED;
      }
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_SAMPLESPERPIXEL,
                                  &samples_per_pixel);
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, samples_per_pixel + 1);
      (void)TIFFSetField(tiff, TIFFTAG_EXTRASAMPLES, extra_samples,
                         &sample_info);
      if (EXTRASAMPLE_ASSOCALPHA == sample_info[0])
        SetQuantumAlphaType(quantum_info, AssociatedQuantumAlpha);
    }
    (void)TIFFSetField(tiff, TIFFTAG_PHOTOMETRIC, photometric);
    switch (quantum_info->format) {
    case FloatingPointQuantumFormat: {
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_IEEEFP);
      (void)TIFFSetField(tiff, TIFFTAG_SMINSAMPLEVALUE, quantum_info->minimum);
      (void)TIFFSetField(tiff, TIFFTAG_SMAXSAMPLEVALUE, quantum_info->maximum);
      break;
    }
    case SignedQuantumFormat: {
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_INT);
      break;
    }
    case UnsignedQuantumFormat: {
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_UINT);
      break;
    }
    default:
      break;
    }
    (void)TIFFSetField(tiff, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    if (PHOTOMETRIC_RGB == photometric)
      if ((PlaneInterlace == image_info->interlace) ||
          (PartitionInterlace == image_info->interlace))
        (void)TIFFSetField(tiff, TIFFTAG_PLANARCONFIG, PLANARCONFIG_SEPARATE);
    predictor = 0;
    switch (compress_tag) {
    case COMPRESSION_JPEG: {
#if defined(JPEG_SUPPORT) if (UndefinedCompressionQuality !=
                                    image_info->quality)(void)
          TIFFSetField(tiff, TIFFTAG_JPEGQUALITY, image_info->quality);
      (void)TIFFSetField(tiff, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RAW);
      if (MagickFalse != IssRGBCompatibleColorspace(image->colorspace)) {
        const char *value;
        (void)TIFFSetField(tiff, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RGB);
        if (YCbCrColorspace == image->colorspace) {
          const char *sampling_factor;
          GeometryInfo geometry_info;
          MagickStatusType flags;
          sampling_factor = (const char *)NULL;
          value = GetImageProperty(image, "jpeg:sampling-factor");
          if ((char *)NULL != value) {
            sampling_factor = value;
            if (MagickFalse != image->debug)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Input sampling-factors=%s",
                                   sampling_factor);
          }
          if ((char *)NULL != image_info->sampling_factor)
            sampling_factor = image_info->sampling_factor;
          if ((const char *)NULL != sampling_factor) {
            flags = ParseGeometry(sampling_factor, &geometry_info);
            if (0 == (flags & SigmaValue))
              geometry_info.sigma = geometry_info.rho;
            (void)TIFFSetField(tiff, TIFFTAG_YCBCRSUBSAMPLING,
                               (uint16)geometry_info.rho,
                               (uint16)geometry_info.sigma);
          }
        }
      }
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (12 == bits_per_sample)
        (void)TIFFSetField(tiff, TIFFTAG_JPEGTABLESMODE, JPEGTABLESMODE_QUANT);
#endif break;
    }
    case COMPRESSION_ADOBE_DEFLATE: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (((PHOTOMETRIC_RGB == photometric) ||
           (PHOTOMETRIC_SEPARATED == photometric) ||
           (PHOTOMETRIC_MINISBLACK == photometric)) &&
          ((8 == bits_per_sample) || (16 == bits_per_sample)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          tiff, TIFFTAG_ZIPQUALITY,
          (long)(UndefinedCompressionQuality == image_info->quality
                     ? 7
                     : MagickMin((ssize_t)image_info->quality / 10, 9)));
      break;
    }
    case COMPRESSION_CCITTFAX3: { /*
Byte-aligned EOL.
*/
      (void)TIFFSetField(tiff, TIFFTAG_GROUP3OPTIONS, 4);
      break;
    }
    case COMPRESSION_CCITTFAX4:
      break;
#if defined(LZMA_SUPPORT) &&
        defined(COMPRESSION_LZMA) case COMPRESSION_LZMA: {
      if (((PHOTOMETRIC_RGB == photometric) ||
           (PHOTOMETRIC_SEPARATED == photometric) ||
           (PHOTOMETRIC_MINISBLACK == photometric)) &&
          ((8 == bits_per_sample) || (16 == bits_per_sample)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          tiff, TIFFTAG_LZMAPRESET,
          (long)(UndefinedCompressionQuality == image_info->quality
                     ? 7
                     : MagickMin((ssize_t)image_info->quality / 10, 9)));
      break;
    }
#endif case COMPRESSION_LZW: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (((PHOTOMETRIC_RGB == photometric) ||
           (PHOTOMETRIC_SEPARATED == photometric) ||
           (PHOTOMETRIC_MINISBLACK == photometric)) &&
          ((8 == bits_per_sample) || (16 == bits_per_sample)))
        predictor = PREDICTOR_HORIZONTAL;
      break;
    }
#if defined(WEBP_SUPPORT) &&
        defined(COMPRESSION_WEBP) case COMPRESSION_WEBP: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (((PHOTOMETRIC_RGB == photometric) ||
           (PHOTOMETRIC_SEPARATED == photometric) ||
           (PHOTOMETRIC_MINISBLACK == photometric)) &&
          ((8 == bits_per_sample) || (16 == bits_per_sample)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(tiff, TIFFTAG_WEBP_LEVEL, mage_info->quality);
      if (100 <= image_info->quality)
        (void)TIFFSetField(tiff, TIFFTAG_WEBP_LOSSLESS, 1);
      break;
    }
#endif #if defined(ZSTD_SUPPORT) &&
        defined(COMPRESSION_ZSTD) case COMPRESSION_ZSTD: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (((PHOTOMETRIC_RGB == photometric) ||
           (PHOTOMETRIC_SEPARATED == photometric) ||
           (PHOTOMETRIC_MINISBLACK == photometric)) &&
          ((8 == bits_per_sample) || (16 == bits_per_sample)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(tiff, TIFFTAG_ZSTD_LEVEL,
                         22 * image_info->quality / 100.0);
      break;
    }
#endif default : break;
    }
    option = GetImageOption(image_info, "tiff:predictor");
    if ((const char *)NULL != option)
      predictor = (size_t)strtol(option, (char **)NULL, 10);
    if (0 != predictor)
      (void)TIFFSetField(tiff, TIFFTAG_PREDICTOR, predictor);
    if ((0.0 != image->x_resolution) && (0.0 != image->y_resolution)) {
      unsigned short units; /*
Set image resolution.
*/
      units = RESUNIT_NONE;
      if (PixelsPerInchResolution == image->units)
        units = RESUNIT_INCH;
      if (PixelsPerCentimeterResolution == image->units)
        units = RESUNIT_CENTIMETER;
      (void)TIFFSetField(tiff, TIFFTAG_RESOLUTIONUNIT, (uint16)units);
      (void)TIFFSetField(tiff, TIFFTAG_XRESOLUTION, image->x_resolution);
      (void)TIFFSetField(tiff, TIFFTAG_YRESOLUTION, image->y_resolution);
      if ((0 > image->page.x) || (0 > image->page.y))
        (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                   CoderError,
                                   "TIFF: negative image positions unsupported",
                                   "%s", image->filename);
      if ((0 < image->page.x) && (0.0 < image->x_resolution)) { /*
Set horizontal image position.
*/
        (void)TIFFSetField(tiff, TIFFTAG_XPOSITION,
                           (float)image->page.x / image->x_resolution);
      }
      if ((0 < image->page.y) && (0.0 < image->y_resolution)) { /*
Set vertical image position.
*/
        (void)TIFFSetField(tiff, TIFFTAG_YPOSITION,
                           (float)image->page.y / image->y_resolution);
      }
    }
    if (0.0 != image->chromaticity.white_point.x) {
      float chromaticity[6]; /*
Set image chromaticity.
*/
      chromaticity[0] = (float)image->chromaticity.red_primary.x;
      chromaticity[1] = (float)image->chromaticity.red_primary.y;
      chromaticity[2] = (float)image->chromaticity.green_primary.x;
      chromaticity[3] = (float)image->chromaticity.green_primary.y;
      chromaticity[4] = (float)image->chromaticity.blue_primary.x;
      chromaticity[5] = (float)image->chromaticity.blue_primary.y;
      (void)TIFFSetField(tiff, TIFFTAG_PRIMARYCHROMATICITIES, chromaticity);
      chromaticity[0] = (float)image->chromaticity.white_point.x;
      chromaticity[1] = (float)image->chromaticity.white_point.y;
      (void)TIFFSetField(tiff, TIFFTAG_WHITEPOINT, chromaticity);
    }
    if ((0 != LocaleCompare(image_info->magick, "PTIF")) &&
        (MagickFalse != image_info->adjoin) && (1 < imageListLength)) {
      (void)TIFFSetField(tiff, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      if (0 != image->scene)
        (void)TIFFSetField(tiff, TIFFTAG_PAGENUMBER, (uint16)image->scene,
                           imageListLength);
    }
    if (UndefinedOrientation != image->orientation)
      (void)TIFFSetField(tiff, TIFFTAG_ORIENTATION, (uint16)image->orientation);
    else
      (void)TIFFSetField(tiff, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    (void)TIFFSetProfiles(tiff, image);
    {
      uint16 page, pages;
      page = (uint16)scene;
      pages = (uint16)imageListLength;
      if ((0 != LocaleCompare(image_info->magick, "PTIF")) &&
          (MagickFalse != image_info->adjoin) && (1 < pages))
        (void)TIFFSetField(tiff, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      (void)TIFFSetField(tiff, TIFFTAG_PAGENUMBER, page, pages);
    }
    (void)TIFFSetProperties(tiff, image_info, image);
    DisableMSCWarning(4127) if (0) RestoreMSCWarning(void)
        TIFFSetEXIFProperties(tiff, image); /*
Write image scanlines.
*/
    if (MagickFalse == GetTIFFInfo(image_info, tiff, &tiff_info))
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    quantum_info->endian = LSBEndian;
    pixels = GetQuantumPixels(quantum_info);
    tiff_info.scanline = GetQuantumPixels(quantum_info);
    switch (photometric) {
    case PHOTOMETRIC_CIELAB:
    case PHOTOMETRIC_YCBCR:
    case PHOTOMETRIC_RGB: { /*
RGB TIFF image.
*/
      switch (image_info->interlace) {
      case NoInterlace:
      default: {
        quantum_type = RGBQuantum;
        if (MagickFalse != image->matte)
          quantum_type = RGBAQuantum;
        for (y = 0; (ssize_t)image->rows > y; y++) {
          register const PixelPacket *magick_restrict p;
          p = GetVirtualPixels(image, 0, y, image->columns, 1,
                               &image->exception);
          if ((const PixelPacket *)NULL == p)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                    quantum_info, quantum_type, pixels,
                                    &image->exception);
          if (-1 == TIFFWritePixels(tiff, &tiff_info, y, 0, image))
            break;
          if ((Image *)NULL == image->previous) {
            status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (MagickFalse == status)
              break;
          }
        }
        break;
      }
      case PlaneInterlace:
      case PartitionInterlace: { /*
Plane interlacing:  RRRRRR...GGGGGG...BBBBBB...
*/
        for (y = 0; (ssize_t)image->rows > y; y++) {
          register const PixelPacket *magick_restrict p;
          p = GetVirtualPixels(image, 0, y, image->columns, 1,
                               &image->exception);
          if ((const PixelPacket *)NULL == p)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                    quantum_info, RedQuantum, pixels,
                                    &image->exception);
          if (-1 == TIFFWritePixels(tiff, &tiff_info, y, 0, image))
            break;
        }
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, SaveImageTag, 100, 400);
          if (MagickFalse == status)
            break;
        }
        for (y = 0; (ssize_t)image->rows > y; y++) {
          register const PixelPacket *magick_restrict p;
          p = GetVirtualPixels(image, 0, y, image->columns, 1,
                               &image->exception);
          if ((const PixelPacket *)NULL == p)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                    quantum_info, GreenQuantum, pixels,
                                    &image->exception);
          if (-1 == TIFFWritePixels(tiff, &tiff_info, y, 1, image))
            break;
        }
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, SaveImageTag, 200, 400);
          if (MagickFalse == status)
            break;
        }
        for (y = 0; (ssize_t)image->rows > y; y++) {
          register const PixelPacket *magick_restrict p;
          p = GetVirtualPixels(image, 0, y, image->columns, 1,
                               &image->exception);
          if ((const PixelPacket *)NULL == p)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                    quantum_info, BlueQuantum, pixels,
                                    &image->exception);
          if (-1 == TIFFWritePixels(tiff, &tiff_info, y, 2, image))
            break;
        }
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, SaveImageTag, 300, 400);
          if (MagickFalse == status)
            break;
        }
        if (MagickFalse != image->matte)
          for (y = 0; (ssize_t)image->rows > y; y++) {
            register const PixelPacket *magick_restrict p;
            p = GetVirtualPixels(image, 0, y, image->columns, 1,
                                 &image->exception);
            if ((const PixelPacket *)NULL == p)
              break;
            (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                      quantum_info, AlphaQuantum, pixels,
                                      &image->exception);
            if (-1 == TIFFWritePixels(tiff, &tiff_info, y, 3, image))
              break;
          }
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, SaveImageTag, 400, 400);
          if (MagickFalse == status)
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
      quantum_type = CMYKQuantum;
      if (MagickFalse != image->matte)
        quantum_type = CMYKAQuantum;
      if (CMYKColorspace != image->colorspace)
        (void)TransformImageColorspace(image, CMYKColorspace);
      for (y = 0; (ssize_t)image->rows > y; y++) {
        register const PixelPacket *magick_restrict p;
        p = GetVirtualPixels(image, 0, y, image->columns, 1, &image->exception);
        if ((const PixelPacket *)NULL == p)
          break;
        (void)ExportQuantumPixels(image, (const CacheView *)NULL, quantum_info,
                                  quantum_type, pixels, &image->exception);
        if (-1 == TIFFWritePixels(tiff, &tiff_info, y, 0, image))
          break;
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (MagickFalse == status)
            break;
        }
      }
      break;
    }
    case PHOTOMETRIC_PALETTE: {
      uint16 *blue, *green, *red; /*
Colormapped TIFF image.
*/
      red = (uint16 *)AcquireQuantumMemory(65536, sizeof(*red));
      green = (uint16 *)AcquireQuantumMemory(65536, sizeof(*green));
      blue = (uint16 *)AcquireQuantumMemory(65536, sizeof(*blue));
      if (((uint16 *)NULL == red) || ((uint16 *)NULL == green) ||
          ((uint16 *)NULL == blue)) {
        if ((uint16 *)NULL != red)
          red = (uint16 *)RelinquishMagickMemory(red);
        if ((uint16 *)NULL != green)
          green = (uint16 *)RelinquishMagickMemory(green);
        if ((uint16 *)NULL != blue)
          blue = (uint16 *)RelinquishMagickMemory(blue);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      } /*
Initialize TIFF colormap.
*/
      (void)memset(red, 0, 65536 * sizeof(*red));
      (void)memset(green, 0, 65536 * sizeof(*green));
      (void)memset(blue, 0, 65536 * sizeof(*blue));
      for (i = 0; (ssize_t)image->colors > i; i++) {
        red[i] = ScaleQuantumToShort(image->colormap[i].red);
        green[i] = ScaleQuantumToShort(image->colormap[i].green);
        blue[i] = ScaleQuantumToShort(image->colormap[i].blue);
      }
      (void)TIFFSetField(tiff, TIFFTAG_COLORMAP, red, green, blue);
      red = (uint16 *)RelinquishMagickMemory(red);
      green = (uint16 *)RelinquishMagickMemory(green);
      blue = (uint16 *)RelinquishMagickMemory(blue);
    }
    default: { /*
Convert PseudoClass packets to contiguous grayscale scanlines.
*/
      quantum_type = IndexQuantum;
      if (MagickFalse != image->matte) {
        if (PHOTOMETRIC_PALETTE != photometric)
          quantum_type = GrayAlphaQuantum;
        else
          quantum_type = IndexAlphaQuantum;
      } else if (PHOTOMETRIC_PALETTE != photometric)
        quantum_type = GrayQuantum;
      for (y = 0; (ssize_t)image->rows > y; y++) {
        register const PixelPacket *magick_restrict p;
        p = GetVirtualPixels(image, 0, y, image->columns, 1, &image->exception);
        if ((const PixelPacket *)NULL == p)
          break;
        (void)ExportQuantumPixels(image, (const CacheView *)NULL, quantum_info,
                                  quantum_type, pixels, &image->exception);
        if (-1 == TIFFWritePixels(tiff, &tiff_info, y, 0, image))
          break;
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (MagickFalse == status)
            break;
        }
      }
      break;
    }
    }
    quantum_info = DestroyQuantumInfo(quantum_info);
    if (LabColorspace == image->colorspace)
      DecodeLabImage(image, &image->exception);
    DestroyTIFFInfo(&tiff_info);
    if (ErrorException < image->exception.severity)
      break;
    DisableMSCWarning(4127) if (0 && (MagickFalse != image_info->verbose))
        RestoreMSCWarning TIFFPrintDirectory(tiff, stdout, MagickFalse);
    (void)TIFFWriteDirectory(tiff);
    image = SyncNextImageInList(image);
    if ((Image *)NULL == image)
      break;
    status = SetImageProgress(image, SaveImagesTag, scene++, imageListLength);
    if (MagickFalse == status)
      break;
  } while (MagickFalse != image_info->adjoin);
  TIFFClose(tiff);
  return (ErrorException < image->exception.severity ? MagickFalse
                                                     : MagickTrue);
}