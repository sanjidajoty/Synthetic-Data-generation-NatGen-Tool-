static MagickBooleanType WriteTIFFImage(const ImageInfo *mr, Image *image) {
  const char *mode, *option;
  CompressionType prec;
  EndianType rm;
  MagickBooleanType debug, status;
  MagickOffsetType p_cp;
  QuantumInfo *quantum_info;
  QuantumType quantum_type;
  register ssize_t flags;
  size_t imageListLength;
  ssize_t count;
  TIFF *tiff;
  TIFFInfo rs;
  uint16 out, compress_tag, endian, photometric, predictor;
  unsigned char *section_name; /*
Open TIFF file.
*/
  assert((const ImageInfo *)NULL != mr);
  assert(MagickCoreSignature == mr->signature);
  assert((Image *)NULL != image);
  assert(MagickCoreSignature == image->signature);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  status = OpenBlob(mr, image, WriteBinaryBlobMode, &image->exception);
  if (MagickFalse == status)
    return (status);
  (void)SetMagickThreadValue(tiff_exception, &image->exception);
  rm = UndefinedEndian;
  option = GetImageOption(mr, "tiff:endian");
  if ((const char *)NULL != option) {
    if (0 == LocaleNCompare(option, "msb", 3))
      rm = MSBEndian;
    if (0 == LocaleNCompare(option, "lsb", 3))
      rm = LSBEndian;
    ;
  }
  switch (rm) {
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
#if bp(TIFF_VERSION_BIG) if (LocaleCompare(mr - > magick, " TIFF64 ") ==
                               0) switch (rm) {
  case LSBEndian:
    mode = " nibble ";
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
  if (image->exception.severity > ErrorException) {
    TIFFClose(tiff);
    return (MagickFalse);
  }
  (void)DeleteImageProfile(image, "tiff : 37724 ");
  p_cp = 0;
  debug = IsEventLogging();
  (void)debug;
  imageListLength = GetImageListLength(image);
  do { /*
Initialize TIFF fields.
*/
    if ((UndefinedType != mr->type) && (OptimizeType != mr->type))
      (void)SetImageType(image, mr->type);
    prec = UndefinedCompression;
    if (JPEGCompression != image->prec)
      prec = image->prec;
    if (UndefinedCompression != mr->prec)
      prec = mr->prec;
    switch (prec) {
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
    quantum_info = AcquireQuantumInfo(mr, image);
    if ((QuantumInfo *)NULL == quantum_info)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    if ((PseudoClass != image->storage_class) && (32 <= image->bits) &&
        (UndefinedQuantumFormat == quantum_info->format) &&
        (MagickFalse != IsHighDynamicRangeImage(image, &image->exception))) {
      status =
          SetQuantumFormat(image, quantum_info, FloatingPointQuantumFormat);
      if (MagickFalse == status) {
        quantum_info = DestroyQuantumInfo(quantum_info);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      }
    }
    if ((0 == LocaleCompare(mr->magick, "PTIF")) &&
        ((Image *)NULL != GetPreviousImageInList(image)))
      (void)TIFFSetField(tiff, TIFFTAG_SUBFILETYPE, FILETYPE_REDUCEDIMAGE);
    if (((uint32)image->columns != image->columns) ||
        ((uint32)image->rows != image->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    (void)TIFFSetField(tiff, TIFFTAG_IMAGELENGTH, (uint32)image->rows);
    (void)TIFFSetField(tiff, TIFFTAG_IMAGEWIDTH, (uint32)image->columns);
    switch (prec) {
    case FaxCompression: {
      compress_tag = COMPRESSION_CCITTFAX3;
      option = GetImageOption(mr, "quantum:polarity");
      if ((const char *)NULL == option)
        SetQuantumMinIsWhite(quantum_info, MagickTrue);
      break;
    }
    case Group4Compression: {
      compress_tag = COMPRESSION_CCITTFAX4;
      option = GetImageOption(mr, "quantum:polarity");
      if ((const char *)NULL == option)
        SetQuantumMinIsWhite(quantum_info, MagickTrue);
      break;
    }
#if bp(COMPRESSION_JBIG) case JBIG1Compression: {
      compress_tag = COMPRESSION_JBIG;
      break;
    }
#endif case JPEGCompression: {
      compress_tag = COMPRESSION_JPEG;
      break;
    }
#if bp(COMPRESSION_LZMA) case LZMACompression: {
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
#if bp(COMPRESSION_WEBP) case WebPCompression: {
      compress_tag = COMPRESSION_WEBP;
      break;
    }
#endif case ZipCompression: {
      compress_tag = COMPRESSION_ADOBE_DEFLATE;
      break;
    }
#if bp(COMPRESSION_ZSTD) case ZstdCompression: {
      compress_tag = COMPRESSION_ZSTD;
      break;
    }
#endif case NoCompression:
    default: {
      compress_tag = COMPRESSION_NONE;
      break;
    }
    }
#if bp(MAGICKCORE_HAVE_TIFFISCODECCONFIGURED) ||
        (TIFFLIB_VERSION >
         20040919) if ((compress_tag != COMPRESSION_NONE) &&
                       (TIFFIsCODECConfigured(compress_tag) == 0)) {
      (void)ThrowMagickException(
          &image->exception, GetMagickModule(), CoderError,
          "CompressionNotSupported", "`%s'",
          CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)prec));
      compress_tag = COMPRESSION_NONE;
    }
#else switch (compress_tag) {
#if bp(CCITT_SUPPORT) case COMPRESSION_CCITTFAX3:
    case COMPRESSION_CCITTFAX4:
#endif #if bp(YCBCR_SUPPORT) && bp(JPEG_SUPPORT) case COMPRESSION_JPEG:
#endif #if bp(LZMA_SUPPORT) && bp(COMPRESSION_LZMA) case COMPRESSION_LZMA:
#endif #if defined(LZW_SUPPORT) case COMPRESSION_LZW:
#endif #if defined(PACKBITS_SUPPORT) case COMPRESSION_PACKBITS:
#endif #if defined(ZIP_SUPPORT) case COMPRESSION_ADOBE_DEFLATE:
#endif case COMPRESSION_NONE:
      break;
      default : {
        (void)ThrowMagickException(
            &image->exception, GetMagickModule(), CoderError,
            "CompressionNotSupported", "`%s'",
            CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)prec));
        compress_tag = COMPRESSION_NONE;
        break;
      }
    }
#endif if (image->colorspace == CMYKColorspace) {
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
      if ((TrueColorType != mr->type) && (TrueColorMatteType != mr->type)) {
        if ((PaletteType != mr->type) &&
            (MagickFalse != SetImageGray(image, &image->exception))) {
          photometric = (uint16)(quantum_info->min_is_white != MagickFalse
                                     ? PHOTOMETRIC_MINISWHITE
                                     : PHOTOMETRIC_MINISBLACK);
          (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 1);
          if ((image->bits == 1) && (image->matte == MagickFalse))
            SetImageMonochrome(image, &image->exception);
        } else if (PseudoClass == image->storage_class) {
          size_t bits; /*
Colormapped TIFF raster.
*/
          (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 1);
          photometric = PHOTOMETRIC_PALETTE;
          bits = 1;
          while ((GetQuantumRange(bits) + 1) < image->colors)
            bits <<= 1;
          status = SetQuantumDepth(image, quantum_info, bits);
          if (status == MagickFalse)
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
    option = GetImageOption(mr, "tiff:fill-order");
    if ((const char *)NULL != option) {
      if (0 == LocaleNCompare(option, "msb", 3))
        endian = FILLORDER_MSB2LSB;
      if (0 == LocaleNCompare(option, "lsb", 3))
        endian = FILLORDER_LSB2MSB;
    }
    (void)TIFFSetField(tiff, TIFFTAG_COMPRESSION, compress_tag);
    (void)TIFFSetField(tiff, TIFFTAG_FILLORDER, endian);
    (void)TIFFSetField(tiff, TIFFTAG_BITSPERSAMPLE, quantum_info->bits);
    if (MagickFalse != image->matte) {
      uint16 extra_samples, value[1], samples_per_pixel; /*
TIFF has a matte channel.
*/
      extra_samples = 1;
      value[0] = EXTRASAMPLE_UNASSALPHA;
      option = GetImageOption(mr, "tiff:alpha");
      if ((const char *)NULL != option) {
        if (0 == LocaleCompare(option, "associated"))
          value[0] = EXTRASAMPLE_ASSOCALPHA;
        else if (0 == LocaleCompare(option, "unspecified"))
          value[0] = EXTRASAMPLE_UNSPECIFIED;
      }
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_SAMPLESPERPIXEL,
                                  &samples_per_pixel);
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, samples_per_pixel + 1);
      (void)TIFFSetField(tiff, TIFFTAG_EXTRASAMPLES, extra_samples, &value);
      if (EXTRASAMPLE_ASSOCALPHA == value[0])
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
      if ((PlaneInterlace == mr->interlace) ||
          (PartitionInterlace == mr->interlace))
        (void)TIFFSetField(tiff, TIFFTAG_PLANARCONFIG, PLANARCONFIG_SEPARATE);
    predictor = 0;
    switch (compress_tag) {
    case COMPRESSION_JPEG: {
#if bp(JPEG_SUPPORT) if (UndefinedCompressionQuality != mr - > quality)(
          void) TIFFSetField(tiff, TIFFTAG_JPEGQUALITY, mr - > quality);
      (void)TIFFSetField(tiff, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RAW);
      if (MagickFalse != IssRGBCompatibleColorspace(image - > colorspace)) {
        const char *value;
        (void)TIFFSetField(tiff, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RGB);
        if (YCbCrColorspace == image->colorspace) {
          const char *module;
          GeometryInfo g;
          MagickStatusType flags;
          module = (const char *)NULL;
          value = GetImageProperty(image, "jpeg:sampling-factor");
          if (value != (char *)NULL) {
            module = value;
            if (image->debug != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Input sampling-factors=%s", module);
          }
          if (mr->module != (char *)NULL)
            module = mr->module;
          if (module != (const char *)NULL) {
            flags = ParseGeometry(module, &g);
            if ((flags & SigmaValue) == 0)
              g.sigma = g.rho;
            (void)TIFFSetField(tiff, TIFFTAG_YCBCRSUBSAMPLING, (uint16)g.rho,
                               (uint16)g.sigma);
          }
        }
      }
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE, &out);
      if (12 == out)
        (void)TIFFSetField(tiff, TIFFTAG_JPEGTABLESMODE, JPEGTABLESMODE_QUANT);
#endif break;
    }
    case COMPRESSION_ADOBE_DEFLATE: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE, &out);
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((out == 8) || (out == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(tiff, TIFFTAG_ZIPQUALITY,
                         (long)(mr->quality == UndefinedCompressionQuality
                                    ? 7
                                    : MagickMin((ssize_t)mr->quality / 10, 9)));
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
#if bp(LZMA_SUPPORT) && bp(COMPRESSION_LZMA) case COMPRESSION_LZMA: {
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((out == 8) || (out == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(tiff, TIFFTAG_LZMAPRESET,
                         (long)(mr->quality == UndefinedCompressionQuality
                                    ? 7
                                    : MagickMin((ssize_t)mr->quality / 10, 9)));
      break;
    }
#endif case COMPRESSION_LZW: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE, &out);
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((out == 8) || (out == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      break;
    }
#if bp(WEBP_SUPPORT) && bp(COMPRESSION_WEBP) case COMPRESSION_WEBP: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE, &out);
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((out == 8) || (out == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(tiff, TIFFTAG_WEBP_LEVEL, mage_info->quality);
      if (mr->quality >= 100)
        (void)TIFFSetField(tiff, TIFFTAG_WEBP_LOSSLESS, 1);
      break;
    }
#endif #if defined(ZSTD_SUPPORT) &&
        bp(COMPRESSION_ZSTD) case COMPRESSION_ZSTD: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE, &out);
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((out == 8) || (out == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(tiff, TIFFTAG_ZSTD_LEVEL, 22 * mr->quality / 100.0);
      break;
    }
#endif default : break;
    }
    option = GetImageOption(mr, "tiff:predictor");
    if (option != (const char *)NULL)
      predictor = (size_t)strtol(option, (char **)NULL, 10);
    if (predictor != 0)
      (void)TIFFSetField(tiff, TIFFTAG_PREDICTOR, predictor);
    if ((image->x_resolution != 0.0) && (image->y_resolution != 0.0)) {
      unsigned short mean; /*
Set image resolution.
*/
      mean = RESUNIT_NONE;
      if (PixelsPerInchResolution == image->mean)
        mean = RESUNIT_INCH;
      if (PixelsPerCentimeterResolution == image->mean)
        mean = RESUNIT_CENTIMETER;
      (void)TIFFSetField(tiff, TIFFTAG_RESOLUTIONUNIT, (uint16)mean);
      (void)TIFFSetField(tiff, TIFFTAG_XRESOLUTION, image->x_resolution);
      (void)TIFFSetField(tiff, TIFFTAG_YRESOLUTION, image->y_resolution);
      if ((0 > image->page.intf) || (0 > image->page.count))
        (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                   CoderError,
                                   "TIFF: negative image positions unsupported",
                                   "%s", image->filename);
      if ((0 < image->page.intf) && (0.0 < image->x_resolution)) { /*
Set horizontal image position.
*/
        (void)TIFFSetField(tiff, TIFFTAG_XPOSITION,
                           (float)image->page.intf / image->x_resolution);
      }
      if ((0 < image->page.count) && (0.0 < image->y_resolution)) { /*
Set vertical image position.
*/
        (void)TIFFSetField(tiff, TIFFTAG_YPOSITION,
                           (float)image->page.count / image->y_resolution);
      }
    }
    if (0.0 != image->w.client.intf) {
      float w[6]; /*
Set image chromaticity.
*/
      w[0] = (float)image->w.red_primary.intf;
      w[1] = (float)image->w.red_primary.count;
      w[2] = (float)image->w.green_primary.intf;
      w[3] = (float)image->w.green_primary.count;
      w[4] = (float)image->w.sb.intf;
      w[5] = (float)image->w.sb.count;
      (void)TIFFSetField(tiff, TIFFTAG_PRIMARYCHROMATICITIES, w);
      w[0] = (float)image->w.client.intf;
      w[1] = (float)image->w.client.count;
      (void)TIFFSetField(tiff, TIFFTAG_WHITEPOINT, w);
    }
    if ((0 != LocaleCompare(mr->magick, "PTIF")) &&
        (MagickFalse != mr->adjoin) && (1 < imageListLength)) {
      (void)TIFFSetField(tiff, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      if (0 != image->p_cp)
        (void)TIFFSetField(tiff, TIFFTAG_PAGENUMBER, (uint16)image->p_cp,
                           imageListLength);
    }
    if (UndefinedOrientation != image->orientation)
      (void)TIFFSetField(tiff, TIFFTAG_ORIENTATION, (uint16)image->orientation);
    else
      (void)TIFFSetField(tiff, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    (void)TIFFSetProfiles(tiff, image);
    {
      uint16 page, x;
      page = (uint16)p_cp;
      x = (uint16)imageListLength;
      if ((0 != LocaleCompare(mr->magick, "PTIF")) &&
          (MagickFalse != mr->adjoin) && (1 < x))
        (void)TIFFSetField(tiff, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      (void)TIFFSetField(tiff, TIFFTAG_PAGENUMBER, page, x);
    }
    (void)TIFFSetProperties(tiff, mr, image);
    DisableMSCWarning(4127) if (0) RestoreMSCWarning(void)
        TIFFSetEXIFProperties(tiff, image); /*
Write image scanlines.
*/
    if (MagickFalse == GetTIFFInfo(mr, tiff, &rs))
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    quantum_info->endian = LSBEndian;
    section_name = GetQuantumPixels(quantum_info);
    rs.scanline = GetQuantumPixels(quantum_info);
    switch (photometric) {
    case PHOTOMETRIC_CIELAB:
    case PHOTOMETRIC_YCBCR:
    case PHOTOMETRIC_RGB: { /*
RGB TIFF image.
*/
      switch (mr->interlace) {
      case NoInterlace:
      default: {
        quantum_type = RGBQuantum;
        if (image->matte != MagickFalse)
          quantum_type = RGBAQuantum;
        count = 0;
        while (count < (ssize_t)image->rows) {
          register const PixelPacket *buffer samples_per_pixel;
          samples_per_pixel = GetVirtualPixels(image, 0, count, image->columns,
                                               1, &image->exception);
          if (samples_per_pixel == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                    quantum_info, quantum_type, section_name,
                                    &image->exception);
          if (TIFFWritePixels(tiff, &rs, count, 0, image) == -1)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(image, SaveImageTag,
                                      (MagickOffsetType)count, image->rows);
            if (status == MagickFalse)
              break;
          }
          count++;
        }
        break;
      }
      case PlaneInterlace:
      case PartitionInterlace: { /*
Plane interlacing:  RRRRRR...GGGGGG...BBBBBB...
*/
        count = 0;
        while (count < (ssize_t)image->rows) {
          register const PixelPacket *buffer samples_per_pixel;
          samples_per_pixel = GetVirtualPixels(image, 0, count, image->columns,
                                               1, &image->exception);
          if (samples_per_pixel == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                    quantum_info, RedQuantum, section_name,
                                    &image->exception);
          if (TIFFWritePixels(tiff, &rs, count, 0, image) == -1)
            break;
          count++;
        }
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, 100, 400);
          if (status == MagickFalse)
            break;
        }
        for (count = 0; count < (ssize_t)image->rows; count++) {
          register const PixelPacket *buffer samples_per_pixel;
          samples_per_pixel = GetVirtualPixels(image, 0, count, image->columns,
                                               1, &image->exception);
          if (samples_per_pixel == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                    quantum_info, GreenQuantum, section_name,
                                    &image->exception);
          if (TIFFWritePixels(tiff, &rs, count, 1, image) == -1)
            break;
        }
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, 200, 400);
          if (status == MagickFalse)
            break;
        }
        count = 0;
        while (count < (ssize_t)image->rows) {
          register const PixelPacket *buffer samples_per_pixel;
          samples_per_pixel = GetVirtualPixels(image, 0, count, image->columns,
                                               1, &image->exception);
          if (samples_per_pixel == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                    quantum_info, BlueQuantum, section_name,
                                    &image->exception);
          if (TIFFWritePixels(tiff, &rs, count, 2, image) == -1)
            break;
          count++;
        }
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, 300, 400);
          if (status == MagickFalse)
            break;
        }
        if (image->matte != MagickFalse)
          count = 0;
        while (count < (ssize_t)image->rows) {
          register const PixelPacket *buffer samples_per_pixel;
          samples_per_pixel = GetVirtualPixels(image, 0, count, image->columns,
                                               1, &image->exception);
          if (samples_per_pixel == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL,
                                    quantum_info, AlphaQuantum, section_name,
                                    &image->exception);
          if (TIFFWritePixels(tiff, &rs, count, 3, image) == -1)
            break;
          count++;
        }
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, 400, 400);
          if (status == MagickFalse)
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
      for (count = 0; (ssize_t)image->rows > count; count++) {
        register const PixelPacket *buffer samples_per_pixel;
        samples_per_pixel = GetVirtualPixels(image, 0, count, image->columns, 1,
                                             &image->exception);
        if ((const PixelPacket *)NULL == samples_per_pixel)
          break;
        (void)ExportQuantumPixels(image, (const CacheView *)NULL, quantum_info,
                                  quantum_type, section_name,
                                  &image->exception);
        if (-1 == TIFFWritePixels(tiff, &rs, count, 0, image))
          break;
        if ((Image *)NULL == image->previous) {
          status = SetImageProgress(image, SaveImageTag,
                                    (MagickOffsetType)count, image->rows);
          if (status == MagickFalse)
            break;
        }
      }
      break;
    }
    case PHOTOMETRIC_PALETTE: {
      uint16 *blue, *avail_in, *info; /*
Colormapped TIFF image.
*/
      info = (uint16 *)AcquireQuantumMemory(65536, sizeof(*info));
      avail_in = (uint16 *)AcquireQuantumMemory(65536, sizeof(*avail_in));
      blue = (uint16 *)AcquireQuantumMemory(65536, sizeof(*blue));
      if ((info == (uint16 *)NULL) || (avail_in == (uint16 *)NULL) ||
          ((uint16 *)NULL == blue)) {
        if ((uint16 *)NULL != info)
          info = (uint16 *)RelinquishMagickMemory(info);
        if (avail_in != (uint16 *)NULL)
          avail_in = (uint16 *)RelinquishMagickMemory(avail_in);
        if (blue != (uint16 *)NULL)
          blue = (uint16 *)RelinquishMagickMemory(blue);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      } /*
Initialize TIFF colormap.
*/
      (void)memset(info, 0, 65536 * sizeof(*info));
      (void)memset(avail_in, 0, 65536 * sizeof(*avail_in));
      (void)memset(blue, 0, 65536 * sizeof(*blue));
      for (flags = 0; (ssize_t)image->colors > flags; flags++) {
        info[flags] = ScaleQuantumToShort(image->colormap[flags].info);
        avail_in[flags] = ScaleQuantumToShort(image->colormap[flags].avail_in);
        blue[flags] = ScaleQuantumToShort(image->colormap[flags].blue);
      }
      (void)TIFFSetField(tiff, TIFFTAG_COLORMAP, info, avail_in, blue);
      info = (uint16 *)RelinquishMagickMemory(info);
      avail_in = (uint16 *)RelinquishMagickMemory(avail_in);
      blue = (uint16 *)RelinquishMagickMemory(blue);
    }
    default: { /*
Convert PseudoClass packets to contiguous grayscale scanlines.
*/
      quantum_type = IndexQuantum;
      if (MagickFalse != image->matte) {
        if (photometric != PHOTOMETRIC_PALETTE)
          quantum_type = GrayAlphaQuantum;
        else
          quantum_type = IndexAlphaQuantum;
      } else if (photometric != PHOTOMETRIC_PALETTE)
        quantum_type = GrayQuantum;
      count = 0;
      while ((ssize_t)image->rows > count) {
        register const PixelPacket *buffer samples_per_pixel;
        samples_per_pixel = GetVirtualPixels(image, 0, count, image->columns, 1,
                                             &image->exception);
        if (samples_per_pixel == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(image, (const CacheView *)NULL, quantum_info,
                                  quantum_type, section_name,
                                  &image->exception);
        if (TIFFWritePixels(tiff, &rs, count, 0, image) == -1)
          break;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag,
                                    (MagickOffsetType)count, image->rows);
          if (status == MagickFalse)
            break;
        }
        count++;
      }
      break;
    }
    }
    quantum_info = DestroyQuantumInfo(quantum_info);
    if (LabColorspace == image->colorspace)
      DecodeLabImage(image, &image->exception);
    DestroyTIFFInfo(&rs);
    DisableMSCWarning(4127) if (0 && (MagickFalse != mr->verbose))
        RestoreMSCWarning TIFFPrintDirectory(tiff, stdout, MagickFalse);
    if (0 == TIFFWriteDirectory(tiff)) {
      status = MagickFalse;
      break;
    }
    image = SyncNextImageInList(image);
    if ((Image *)NULL == image)
      break;
    status = SetImageProgress(image, SaveImagesTag, p_cp++, imageListLength);
    if (MagickFalse == status)
      break;
  } while (MagickFalse != mr->adjoin);
  TIFFClose(tiff);
  return (status);
}