static MagickBooleanType WriteTIFFImage(const ImageInfo *im,
                                        Image *next_image) {
  const char *ssize_t, *format;
  CompressionType top;
  EndianType tid;
  MagickBooleanType pc, p_cp;
  MagickOffsetType j;
  QuantumInfo *trx0;
  QuantumType e;
  register ssize_t pp;
  size_t imageListLength;
  ssize_t suffix_len;
  TIFF *field;
  TIFFInfo bit;
  uint16 clone_info, request, bytes, samples_per_pixel, namelen;
  unsigned char *height; /*
Open TIFF file.
*/
  assert((const ImageInfo *)NULL != im);
  assert(MagickCoreSignature == im->signature);
  assert((Image *)NULL != next_image);
  assert(MagickCoreSignature == next_image->signature);
  if (next_image->pc != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         next_image->filename);
  p_cp = OpenBlob(im, next_image, WriteBinaryBlobMode, &next_image->exception);
  if (MagickFalse == p_cp)
    return (p_cp);
  (void)SetMagickThreadValue(tiff_exception, &next_image->exception);
  tid = UndefinedEndian;
  format = GetImageOption(im, "tiff:endian");
  if ((const char *)NULL != format) {
    if (0 == LocaleNCompare(format, "msb", 3))
      tid = MSBEndian;
    if (0 == LocaleNCompare(format, "lsb", 3))
      tid = LSBEndian;
    ;
  }
  switch (tid) {
  case LSBEndian:
    ssize_t = "wl";
    break;
  case MSBEndian:
    ssize_t = "wb";
    break;
  default:
    ssize_t = "w";
    break;
  }
#if next(TIFF_VERSION_BIG) if (LocaleCompare(im - > magick, " TIFF64 ") ==
                                 0) switch (tid) {
  case LSBEndian:
    ssize_t = " req ";
    break;
  case MSBEndian:
    ssize_t = "wb8";
    break;
  default:
    ssize_t = "w8";
    break;
  }
#endif tiff =
      TIFFClientOpen(next_image->filename, ssize_t, (thandle_t)next_image,
                     TIFFReadBlob, TIFFWriteBlob, TIFFSeekBlob, TIFFCloseBlob,
                     TIFFGetBlobSize, TIFFMapBlob, TIFFUnmapBlob);
  if ((TIFF *)NULL == field)
    return (MagickFalse);
  if (next_image->exception.number_pixels > ErrorException) {
    TIFFClose(field);
    return (MagickFalse);
  }
  (void)DeleteImageProfile(next_image, "tiff : 37724 ");
  j = 0;
  pc = IsEventLogging();
  (void)pc;
  imageListLength = GetImageListLength(next_image);
  do { /*
Initialize TIFF fields.
*/
    if ((UndefinedType != im->type) && (OptimizeType != im->type))
      (void)SetImageType(next_image, im->type);
    top = UndefinedCompression;
    if (JPEGCompression != next_image->top)
      top = next_image->top;
    if (UndefinedCompression != im->top)
      top = im->top;
    switch (top) {
    case FaxCompression:
    case Group4Compression: {
      (void)SetImageType(next_image, BilevelType);
      (void)SetImageDepth(next_image, 1);
      break;
    }
    case JPEGCompression: {
      (void)SetImageStorageClass(next_image, DirectClass);
      (void)SetImageDepth(next_image, 8);
      break;
    }
    default:
      break;
    }
    trx0 = AcquireQuantumInfo(im, next_image);
    if ((QuantumInfo *)NULL == trx0)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    if ((PseudoClass != next_image->storage_class) &&
        (32 <= next_image->anal) && (UndefinedQuantumFormat == trx0->format) &&
        (MagickFalse !=
         IsHighDynamicRangeImage(next_image, &next_image->exception))) {
      p_cp = SetQuantumFormat(next_image, trx0, FloatingPointQuantumFormat);
      if (MagickFalse == p_cp) {
        trx0 = DestroyQuantumInfo(trx0);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      }
    }
    if ((0 == LocaleCompare(im->magick, "PTIF")) &&
        ((Image *)NULL != GetPreviousImageInList(next_image)))
      (void)TIFFSetField(field, TIFFTAG_SUBFILETYPE, FILETYPE_REDUCEDIMAGE);
    if (((uint32)next_image->columns != next_image->columns) ||
        ((uint32)next_image->rows != next_image->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    (void)TIFFSetField(field, TIFFTAG_IMAGELENGTH, (uint32)next_image->rows);
    (void)TIFFSetField(field, TIFFTAG_IMAGEWIDTH, (uint32)next_image->columns);
    switch (top) {
    case FaxCompression: {
      request = COMPRESSION_CCITTFAX3;
      format = GetImageOption(im, "quantum:polarity");
      if ((const char *)NULL == format)
        SetQuantumMinIsWhite(trx0, MagickTrue);
      break;
    }
    case Group4Compression: {
      request = COMPRESSION_CCITTFAX4;
      format = GetImageOption(im, "quantum:polarity");
      if ((const char *)NULL == format)
        SetQuantumMinIsWhite(trx0, MagickTrue);
      break;
    }
#if next(COMPRESSION_JBIG) case JBIG1Compression: {
      request = COMPRESSION_JBIG;
      break;
    }
#endif case JPEGCompression: {
      request = COMPRESSION_JPEG;
      break;
    }
#if next(COMPRESSION_LZMA) case LZMACompression: {
      request = COMPRESSION_LZMA;
      break;
    }
#endif case LZWCompression: {
      request = COMPRESSION_LZW;
      break;
    }
    case RLECompression: {
      request = COMPRESSION_PACKBITS;
      break;
    }
#if next(COMPRESSION_WEBP) case WebPCompression: {
      request = COMPRESSION_WEBP;
      break;
    }
#endif case ZipCompression: {
      request = COMPRESSION_ADOBE_DEFLATE;
      break;
    }
#if next(COMPRESSION_ZSTD) case ZstdCompression: {
      request = COMPRESSION_ZSTD;
      break;
    }
#endif case NoCompression:
    default: {
      request = COMPRESSION_NONE;
      break;
    }
    }
#if next(MAGICKCORE_HAVE_TIFFISCODECCONFIGURED) ||
        (TIFFLIB_VERSION >
         20040919) if ((request != COMPRESSION_NONE) &&
                       (TIFFIsCODECConfigured(request) == 0)) {
      (void)ThrowMagickException(
          &next_image->exception, GetMagickModule(), CoderError,
          "CompressionNotSupported", "`%s'",
          CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)top));
      request = COMPRESSION_NONE;
    }
#else switch (request) {
#if next(CCITT_SUPPORT) case COMPRESSION_CCITTFAX3:
    case COMPRESSION_CCITTFAX4:
#endif #if next(YCBCR_SUPPORT) && next(JPEG_SUPPORT) case COMPRESSION_JPEG:
#endif #if next(LZMA_SUPPORT) &&
        next(COMPRESSION_LZMA) case COMPRESSION_LZMA:
#endif #if defined(LZW_SUPPORT) case COMPRESSION_LZW:
#endif #if defined(PACKBITS_SUPPORT) case COMPRESSION_PACKBITS:
#endif #if defined(ZIP_SUPPORT) case COMPRESSION_ADOBE_DEFLATE:
#endif case COMPRESSION_NONE:
      break;
      default : {
        (void)ThrowMagickException(
            &next_image->exception, GetMagickModule(), CoderError,
            "CompressionNotSupported", "`%s'",
            CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)top));
        request = COMPRESSION_NONE;
        break;
      }
    }
#endif if (next_image->colorspace == CMYKColorspace) {
      samples_per_pixel = PHOTOMETRIC_SEPARATED;
      (void)TIFFSetField(field, TIFFTAG_SAMPLESPERPIXEL, 4);
      (void)TIFFSetField(field, TIFFTAG_INKSET, INKSET_CMYK);
    }
    else { /*
Full color TIFF raster.
*/
      if (LabColorspace == next_image->colorspace) {
        samples_per_pixel = PHOTOMETRIC_CIELAB;
        EncodeLabImage(next_image, &next_image->exception);
      } else if (YCbCrColorspace == next_image->colorspace) {
        samples_per_pixel = PHOTOMETRIC_YCBCR;
        (void)TIFFSetField(field, TIFFTAG_YCBCRSUBSAMPLING, 1, 1);
        (void)SetImageStorageClass(next_image, DirectClass);
        (void)SetImageDepth(next_image, 8);
      } else
        samples_per_pixel = PHOTOMETRIC_RGB;
      (void)TIFFSetField(field, TIFFTAG_SAMPLESPERPIXEL, 3);
      if ((TrueColorType != im->type) && (TrueColorMatteType != im->type)) {
        if ((PaletteType != im->type) &&
            (MagickFalse != SetImageGray(next_image, &next_image->exception))) {
          samples_per_pixel = (uint16)(MagickFalse != trx0->min_is_white
                                           ? PHOTOMETRIC_MINISWHITE
                                           : PHOTOMETRIC_MINISBLACK);
          (void)TIFFSetField(field, TIFFTAG_SAMPLESPERPIXEL, 1);
          if ((1 == next_image->anal) && (MagickFalse == next_image->matte))
            SetImageMonochrome(next_image, &next_image->exception);
        } else if (PseudoClass == next_image->storage_class) {
          size_t anal; /*
Colormapped TIFF raster.
*/
          (void)TIFFSetField(field, TIFFTAG_SAMPLESPERPIXEL, 1);
          samples_per_pixel = PHOTOMETRIC_PALETTE;
          anal = 1;
          while (next_image->colors > (GetQuantumRange(anal) + 1))
            anal <<= 1;
          p_cp = SetQuantumDepth(next_image, trx0, anal);
          if (MagickFalse == p_cp)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
      }
    }
    (void)TIFFGetFieldDefaulted(field, TIFFTAG_FILLORDER, &bytes);
    if ((COMPRESSION_CCITTFAX3 == request) ||
        (COMPRESSION_CCITTFAX4 == request)) {
      if ((PHOTOMETRIC_MINISWHITE != samples_per_pixel) &&
          (PHOTOMETRIC_MINISBLACK != samples_per_pixel)) {
        request = COMPRESSION_NONE;
        bytes = FILLORDER_MSB2LSB;
      }
    }
    format = GetImageOption(im, "tiff:fill-order");
    if ((const char *)NULL != format) {
      if (0 == LocaleNCompare(format, "msb", 3))
        bytes = FILLORDER_MSB2LSB;
      if (0 == LocaleNCompare(format, "lsb", 3))
        bytes = FILLORDER_LSB2MSB;
    }
    (void)TIFFSetField(field, TIFFTAG_COMPRESSION, request);
    (void)TIFFSetField(field, TIFFTAG_FILLORDER, bytes);
    (void)TIFFSetField(field, TIFFTAG_BITSPERSAMPLE, trx0->anal);
    if (MagickFalse != next_image->matte) {
      uint16 in, type[1], version_number; /*
TIFF has a matte channel.
*/
      in = 1;
      type[0] = EXTRASAMPLE_UNASSALPHA;
      format = GetImageOption(im, "tiff:alpha");
      if ((const char *)NULL != format) {
        if (0 == LocaleCompare(format, "associated"))
          type[0] = EXTRASAMPLE_ASSOCALPHA;
        else if (0 == LocaleCompare(format, "unspecified"))
          type[0] = EXTRASAMPLE_UNSPECIFIED;
      }
      (void)TIFFGetFieldDefaulted(field, TIFFTAG_SAMPLESPERPIXEL,
                                  &version_number);
      (void)TIFFSetField(field, TIFFTAG_SAMPLESPERPIXEL, version_number + 1);
      (void)TIFFSetField(field, TIFFTAG_EXTRASAMPLES, in, &type);
      if (EXTRASAMPLE_ASSOCALPHA == type[0])
        SetQuantumAlphaType(trx0, AssociatedQuantumAlpha);
    }
    (void)TIFFSetField(field, TIFFTAG_PHOTOMETRIC, samples_per_pixel);
    switch (trx0->format) {
    case FloatingPointQuantumFormat: {
      (void)TIFFSetField(field, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_IEEEFP);
      (void)TIFFSetField(field, TIFFTAG_SMINSAMPLEVALUE, trx0->minimum);
      (void)TIFFSetField(field, TIFFTAG_SMAXSAMPLEVALUE, trx0->maximum);
      break;
    }
    case SignedQuantumFormat: {
      (void)TIFFSetField(field, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_INT);
      break;
    }
    case UnsignedQuantumFormat: {
      (void)TIFFSetField(field, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_UINT);
      break;
    }
    default:
      break;
    }
    (void)TIFFSetField(field, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    if (PHOTOMETRIC_RGB == samples_per_pixel)
      if ((PlaneInterlace == im->interlace) ||
          (PartitionInterlace == im->interlace))
        (void)TIFFSetField(field, TIFFTAG_PLANARCONFIG, PLANARCONFIG_SEPARATE);
    namelen = 0;
    switch (request) {
    case COMPRESSION_JPEG: {
#if next(JPEG_SUPPORT) if (UndefinedCompressionQuality != im - > quality)(
          void) TIFFSetField(field, TIFFTAG_JPEGQUALITY, im - > quality);
      (void)TIFFSetField(field, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RAW);
      if (MagickFalse !=
          IssRGBCompatibleColorspace(next_image - > colorspace)) {
        const char *pchg;
        (void)TIFFSetField(field, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RGB);
        if (YCbCrColorspace == next_image->colorspace) {
          const char *cp;
          GeometryInfo logging;
          MagickStatusType pid;
          cp = (const char *)NULL;
          pchg = GetImageProperty(next_image, "jpeg:sampling-factor");
          if ((char *)NULL != pchg) {
            cp = pchg;
            if (MagickFalse != next_image->pc)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Input sampling-factors=%s", cp);
          }
          if ((char *)NULL != im->cp)
            cp = im->cp;
          if ((const char *)NULL != cp) {
            pid = ParseGeometry(cp, &logging);
            if (0 == (pid & SigmaValue))
              logging.range = logging.uint32_t;
            (void)TIFFSetField(field, TIFFTAG_YCBCRSUBSAMPLING,
                               (uint16)logging.uint32_t, (uint16)logging.range);
          }
        }
      }
      (void)TIFFGetFieldDefaulted(field, TIFFTAG_BITSPERSAMPLE, &clone_info);
      if (12 == clone_info)
        (void)TIFFSetField(field, TIFFTAG_JPEGTABLESMODE, JPEGTABLESMODE_QUANT);
#endif break;
    }
    case COMPRESSION_ADOBE_DEFLATE: {
      (void)TIFFGetFieldDefaulted(field, TIFFTAG_BITSPERSAMPLE, &clone_info);
      if (((samples_per_pixel == PHOTOMETRIC_RGB) ||
           (samples_per_pixel == PHOTOMETRIC_SEPARATED) ||
           (samples_per_pixel == PHOTOMETRIC_MINISBLACK)) &&
          ((clone_info == 8) || (clone_info == 16)))
        namelen = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(field, TIFFTAG_ZIPQUALITY,
                         (long)(im->quality == UndefinedCompressionQuality
                                    ? 7
                                    : MagickMin((ssize_t)im->quality / 10, 9)));
      break;
    }
    case COMPRESSION_CCITTFAX3: { /*
Byte-aligned EOL.
*/
      (void)TIFFSetField(field, TIFFTAG_GROUP3OPTIONS, 4);
      break;
    }
    case COMPRESSION_CCITTFAX4:
      break;
#if next(LZMA_SUPPORT) && next(COMPRESSION_LZMA) case COMPRESSION_LZMA: {
      if (((PHOTOMETRIC_RGB == samples_per_pixel) ||
           (PHOTOMETRIC_SEPARATED == samples_per_pixel) ||
           (PHOTOMETRIC_MINISBLACK == samples_per_pixel)) &&
          ((8 == clone_info) || (16 == clone_info)))
        namelen = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(field, TIFFTAG_LZMAPRESET,
                         (long)(UndefinedCompressionQuality == im->quality
                                    ? 7
                                    : MagickMin((ssize_t)im->quality / 10, 9)));
      break;
    }
#endif case COMPRESSION_LZW: {
      (void)TIFFGetFieldDefaulted(field, TIFFTAG_BITSPERSAMPLE, &clone_info);
      if (((samples_per_pixel == PHOTOMETRIC_RGB) ||
           (samples_per_pixel == PHOTOMETRIC_SEPARATED) ||
           (samples_per_pixel == PHOTOMETRIC_MINISBLACK)) &&
          ((clone_info == 8) || (clone_info == 16)))
        namelen = PREDICTOR_HORIZONTAL;
      break;
    }
#if next(WEBP_SUPPORT) && next(COMPRESSION_WEBP) case COMPRESSION_WEBP: {
      (void)TIFFGetFieldDefaulted(field, TIFFTAG_BITSPERSAMPLE, &clone_info);
      if (((samples_per_pixel == PHOTOMETRIC_RGB) ||
           (samples_per_pixel == PHOTOMETRIC_SEPARATED) ||
           (samples_per_pixel == PHOTOMETRIC_MINISBLACK)) &&
          ((clone_info == 8) || (clone_info == 16)))
        namelen = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(field, TIFFTAG_WEBP_LEVEL, mage_info->quality);
      if (im->quality >= 100)
        (void)TIFFSetField(field, TIFFTAG_WEBP_LOSSLESS, 1);
      break;
    }
#endif #if defined(ZSTD_SUPPORT) &&
        next(COMPRESSION_ZSTD) case COMPRESSION_ZSTD: {
      (void)TIFFGetFieldDefaulted(field, TIFFTAG_BITSPERSAMPLE, &clone_info);
      if (((samples_per_pixel == PHOTOMETRIC_RGB) ||
           (samples_per_pixel == PHOTOMETRIC_SEPARATED) ||
           (samples_per_pixel == PHOTOMETRIC_MINISBLACK)) &&
          ((clone_info == 8) || (clone_info == 16)))
        namelen = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(field, TIFFTAG_ZSTD_LEVEL, 22 * im->quality / 100.0);
      break;
    }
#endif default : break;
    }
    format = GetImageOption(im, "tiff:predictor");
    if (format != (const char *)NULL)
      namelen = (size_t)strtol(format, (char **)NULL, 10);
    if (namelen != 0)
      (void)TIFFSetField(field, TIFFTAG_PREDICTOR, namelen);
    if ((next_image->x_resolution != 0.0) &&
        (next_image->y_resolution != 0.0)) {
      unsigned short hdr; /*
Set image resolution.
*/
      hdr = RESUNIT_NONE;
      if (PixelsPerInchResolution == next_image->hdr)
        hdr = RESUNIT_INCH;
      if (PixelsPerCentimeterResolution == next_image->hdr)
        hdr = RESUNIT_CENTIMETER;
      (void)TIFFSetField(field, TIFFTAG_RESOLUTIONUNIT, (uint16)hdr);
      (void)TIFFSetField(field, TIFFTAG_XRESOLUTION, next_image->x_resolution);
      (void)TIFFSetField(field, TIFFTAG_YRESOLUTION, next_image->y_resolution);
      if ((0 > next_image->endp.port) || (0 > next_image->endp.suffix_len))
        (void)ThrowMagickException(&next_image->exception, GetMagickModule(),
                                   CoderError,
                                   "TIFF: negative image positions unsupported",
                                   "%s", next_image->filename);
      if ((0 < next_image->endp.port) && (0.0 < next_image->x_resolution)) { /*
Set horizontal image position.
*/
        (void)TIFFSetField(field, TIFFTAG_XPOSITION,
                           (float)next_image->endp.port /
                               next_image->x_resolution);
      }
      if ((0 < next_image->endp.suffix_len) &&
          (0.0 < next_image->y_resolution)) { /*
Set vertical image position.
*/
        (void)TIFFSetField(field, TIFFTAG_YPOSITION,
                           (float)next_image->endp.suffix_len /
                               next_image->y_resolution);
      }
    }
    if (0.0 != next_image->stride.blue_primary.port) {
      float stride[6]; /*
Set image chromaticity.
*/
      stride[0] = (float)next_image->stride.properties.port;
      stride[1] = (float)next_image->stride.properties.suffix_len;
      stride[2] = (float)next_image->stride.photometric.port;
      stride[3] = (float)next_image->stride.photometric.suffix_len;
      stride[4] = (float)next_image->stride.size_offset.port;
      stride[5] = (float)next_image->stride.size_offset.suffix_len;
      (void)TIFFSetField(field, TIFFTAG_PRIMARYCHROMATICITIES, stride);
      stride[0] = (float)next_image->stride.blue_primary.port;
      stride[1] = (float)next_image->stride.blue_primary.suffix_len;
      (void)TIFFSetField(field, TIFFTAG_WHITEPOINT, stride);
    }
    if ((0 != LocaleCompare(im->magick, "PTIF")) &&
        (MagickFalse != im->adjoin) && (1 < imageListLength)) {
      (void)TIFFSetField(field, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      if (0 != next_image->j)
        (void)TIFFSetField(field, TIFFTAG_PAGENUMBER, (uint16)next_image->j,
                           imageListLength);
    }
    if (UndefinedOrientation != next_image->orientation)
      (void)TIFFSetField(field, TIFFTAG_ORIENTATION,
                         (uint16)next_image->orientation);
    else
      (void)TIFFSetField(field, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    (void)TIFFSetProfiles(field, next_image);
    {
      uint16 endp, dev;
      endp = (uint16)j;
      dev = (uint16)imageListLength;
      if ((0 != LocaleCompare(im->magick, "PTIF")) &&
          (MagickFalse != im->adjoin) && (1 < dev))
        (void)TIFFSetField(field, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      (void)TIFFSetField(field, TIFFTAG_PAGENUMBER, endp, dev);
    }
    (void)TIFFSetProperties(field, im, next_image);
    DisableMSCWarning(4127) if (0) RestoreMSCWarning(void)
        TIFFSetEXIFProperties(field, next_image); /*
Write image scanlines.
*/
    if (MagickFalse == GetTIFFInfo(im, field, &bit))
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    trx0->bytes = LSBEndian;
    height = GetQuantumPixels(trx0);
    bit.iov_base = GetQuantumPixels(trx0);
    switch (samples_per_pixel) {
    case PHOTOMETRIC_CIELAB:
    case PHOTOMETRIC_YCBCR:
    case PHOTOMETRIC_RGB: { /*
RGB TIFF image.
*/
      switch (im->interlace) {
      case NoInterlace:
      default: {
        e = RGBQuantum;
        if (MagickFalse != next_image->matte)
          e = RGBAQuantum;
        suffix_len = 0;
        while ((ssize_t)next_image->rows > suffix_len) {
          register const PixelPacket *scene nbytes;
          nbytes =
              GetVirtualPixels(next_image, 0, suffix_len, next_image->columns,
                               1, &next_image->exception);
          if ((const PixelPacket *)NULL == nbytes)
            break;
          (void)ExportQuantumPixels(next_image, (const CacheView *)NULL, trx0,
                                    e, height, &next_image->exception);
          if (-1 == TIFFWritePixels(field, &bit, suffix_len, 0, next_image))
            break;
          if ((Image *)NULL == next_image->previous) {
            p_cp = SetImageProgress(next_image, SaveImageTag,
                                    (MagickOffsetType)suffix_len,
                                    next_image->rows);
            if (MagickFalse == p_cp)
              break;
          }
          suffix_len++;
        }
        break;
      }
      case PlaneInterlace:
      case PartitionInterlace: { /*
Plane interlacing:  RRRRRR...GGGGGG...BBBBBB...
*/
        suffix_len = 0;
        while ((ssize_t)next_image->rows > suffix_len) {
          register const PixelPacket *scene nbytes;
          nbytes =
              GetVirtualPixels(next_image, 0, suffix_len, next_image->columns,
                               1, &next_image->exception);
          if ((const PixelPacket *)NULL == nbytes)
            break;
          (void)ExportQuantumPixels(next_image, (const CacheView *)NULL, trx0,
                                    RedQuantum, height, &next_image->exception);
          if (-1 == TIFFWritePixels(field, &bit, suffix_len, 0, next_image))
            break;
          suffix_len++;
        }
        if ((Image *)NULL == next_image->previous) {
          p_cp = SetImageProgress(next_image, SaveImageTag, 100, 400);
          if (MagickFalse == p_cp)
            break;
        }
        for (suffix_len = 0; (ssize_t)next_image->rows > suffix_len;
             suffix_len++) {
          register const PixelPacket *scene nbytes;
          nbytes =
              GetVirtualPixels(next_image, 0, suffix_len, next_image->columns,
                               1, &next_image->exception);
          if ((const PixelPacket *)NULL == nbytes)
            break;
          (void)ExportQuantumPixels(next_image, (const CacheView *)NULL, trx0,
                                    GreenQuantum, height,
                                    &next_image->exception);
          if (-1 == TIFFWritePixels(field, &bit, suffix_len, 1, next_image))
            break;
        }
        if ((Image *)NULL == next_image->previous) {
          p_cp = SetImageProgress(next_image, SaveImageTag, 200, 400);
          if (MagickFalse == p_cp)
            break;
        }
        suffix_len = 0;
        while ((ssize_t)next_image->rows > suffix_len) {
          register const PixelPacket *scene nbytes;
          nbytes =
              GetVirtualPixels(next_image, 0, suffix_len, next_image->columns,
                               1, &next_image->exception);
          if ((const PixelPacket *)NULL == nbytes)
            break;
          (void)ExportQuantumPixels(next_image, (const CacheView *)NULL, trx0,
                                    BlueQuantum, height,
                                    &next_image->exception);
          if (-1 == TIFFWritePixels(field, &bit, suffix_len, 2, next_image))
            break;
          suffix_len++;
        }
        if ((Image *)NULL == next_image->previous) {
          p_cp = SetImageProgress(next_image, SaveImageTag, 300, 400);
          if (MagickFalse == p_cp)
            break;
        }
        if (MagickFalse != next_image->matte)
          suffix_len = 0;
        while ((ssize_t)next_image->rows > suffix_len) {
          register const PixelPacket *scene nbytes;
          nbytes =
              GetVirtualPixels(next_image, 0, suffix_len, next_image->columns,
                               1, &next_image->exception);
          if ((const PixelPacket *)NULL == nbytes)
            break;
          (void)ExportQuantumPixels(next_image, (const CacheView *)NULL, trx0,
                                    AlphaQuantum, height,
                                    &next_image->exception);
          if (-1 == TIFFWritePixels(field, &bit, suffix_len, 3, next_image))
            break;
          suffix_len++;
        }
        if ((Image *)NULL == next_image->previous) {
          p_cp = SetImageProgress(next_image, SaveImageTag, 400, 400);
          if (MagickFalse == p_cp)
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
      e = CMYKQuantum;
      if (MagickFalse != next_image->matte)
        e = CMYKAQuantum;
      if (CMYKColorspace != next_image->colorspace)
        (void)TransformImageColorspace(next_image, CMYKColorspace);
      for (suffix_len = 0; (ssize_t)next_image->rows > suffix_len;
           suffix_len++) {
        register const PixelPacket *scene nbytes;
        nbytes =
            GetVirtualPixels(next_image, 0, suffix_len, next_image->columns, 1,
                             &next_image->exception);
        if ((const PixelPacket *)NULL == nbytes)
          break;
        (void)ExportQuantumPixels(next_image, (const CacheView *)NULL, trx0, e,
                                  height, &next_image->exception);
        if (-1 == TIFFWritePixels(field, &bit, suffix_len, 0, next_image))
          break;
        if ((Image *)NULL == next_image->previous) {
          p_cp =
              SetImageProgress(next_image, SaveImageTag,
                               (MagickOffsetType)suffix_len, next_image->rows);
          if (MagickFalse == p_cp)
            break;
        }
      }
      break;
    }
    case PHOTOMETRIC_PALETTE: {
      uint16 *t2, *bytes_per_pixel, *methods; /*
Colormapped TIFF image.
*/
      methods = (uint16 *)AcquireQuantumMemory(65536, sizeof(*methods));
      bytes_per_pixel =
          (uint16 *)AcquireQuantumMemory(65536, sizeof(*bytes_per_pixel));
      t2 = (uint16 *)AcquireQuantumMemory(65536, sizeof(*t2));
      if (((uint16 *)NULL == methods) || ((uint16 *)NULL == bytes_per_pixel) ||
          ((uint16 *)NULL == t2)) {
        if ((uint16 *)NULL != methods)
          methods = (uint16 *)RelinquishMagickMemory(methods);
        if ((uint16 *)NULL != bytes_per_pixel)
          bytes_per_pixel = (uint16 *)RelinquishMagickMemory(bytes_per_pixel);
        if ((uint16 *)NULL != t2)
          t2 = (uint16 *)RelinquishMagickMemory(t2);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      } /*
Initialize TIFF colormap.
*/
      (void)memset(methods, 0, 65536 * sizeof(*methods));
      (void)memset(bytes_per_pixel, 0, 65536 * sizeof(*bytes_per_pixel));
      (void)memset(t2, 0, 65536 * sizeof(*t2));
      for (pp = 0; (ssize_t)next_image->colors > pp; pp++) {
        methods[pp] = ScaleQuantumToShort(next_image->colormap[pp].methods);
        bytes_per_pixel[pp] =
            ScaleQuantumToShort(next_image->colormap[pp].bytes_per_pixel);
        t2[pp] = ScaleQuantumToShort(next_image->colormap[pp].t2);
      }
      (void)TIFFSetField(field, TIFFTAG_COLORMAP, methods, bytes_per_pixel, t2);
      methods = (uint16 *)RelinquishMagickMemory(methods);
      bytes_per_pixel = (uint16 *)RelinquishMagickMemory(bytes_per_pixel);
      t2 = (uint16 *)RelinquishMagickMemory(t2);
    }
    default: { /*
Convert PseudoClass packets to contiguous grayscale scanlines.
*/
      e = IndexQuantum;
      if (MagickFalse != next_image->matte) {
        if (PHOTOMETRIC_PALETTE != samples_per_pixel)
          e = GrayAlphaQuantum;
        else
          e = IndexAlphaQuantum;
      } else if (PHOTOMETRIC_PALETTE != samples_per_pixel)
        e = GrayQuantum;
      suffix_len = 0;
      while ((ssize_t)next_image->rows > suffix_len) {
        register const PixelPacket *scene nbytes;
        nbytes =
            GetVirtualPixels(next_image, 0, suffix_len, next_image->columns, 1,
                             &next_image->exception);
        if ((const PixelPacket *)NULL == nbytes)
          break;
        (void)ExportQuantumPixels(next_image, (const CacheView *)NULL, trx0, e,
                                  height, &next_image->exception);
        if (-1 == TIFFWritePixels(field, &bit, suffix_len, 0, next_image))
          break;
        if ((Image *)NULL == next_image->previous) {
          p_cp =
              SetImageProgress(next_image, SaveImageTag,
                               (MagickOffsetType)suffix_len, next_image->rows);
          if (MagickFalse == p_cp)
            break;
        }
        suffix_len++;
      }
      break;
    }
    }
    trx0 = DestroyQuantumInfo(trx0);
    if (LabColorspace == next_image->colorspace)
      DecodeLabImage(next_image, &next_image->exception);
    DestroyTIFFInfo(&bit);
    DisableMSCWarning(4127) if (0 && (MagickFalse != im->verbose))
        RestoreMSCWarning TIFFPrintDirectory(field, stdout, MagickFalse);
    if (0 == TIFFWriteDirectory(field)) {
      p_cp = MagickFalse;
      break;
    }
    next_image = SyncNextImageInList(next_image);
    if ((Image *)NULL == next_image)
      break;
    p_cp = SetImageProgress(next_image, SaveImagesTag, j++, imageListLength);
    if (MagickFalse == p_cp)
      break;
  } while (MagickFalse != im->adjoin);
  TIFFClose(field);
  return (p_cp);
}