static MagickBooleanType WriteTIFFImage(const ImageInfo *image_info,
                                        Image *image) {
  const char *pixel, *option;
  CompressionType addr;
  EndianType endian_type;
  MagickBooleanType debug, status;
  MagickOffsetType config;
  QuantumInfo *uid;
  QuantumType dev;
  register ssize_t data;
  size_t imageListLength;
  ssize_t y;
  TIFF *r;
  TIFFInfo tiff_info;
  uint16 bits_per_sample, compress_tag, endian, photometric, width;
  unsigned char *pixels; /*
Open TIFF file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  assert(image != (Image *)NULL);
  assert(image->signature == MagickCoreSignature);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  status = OpenBlob(image_info, image, WriteBinaryBlobMode, &image->exception);
  if (status == MagickFalse)
    return (status);
  (void)SetMagickThreadValue(tiff_exception, &image->exception);
  endian_type = UndefinedEndian;
  option = GetImageOption(image_info, "tiff:endian");
  if (option != (const char *)NULL) {
    if (LocaleNCompare(option, "msb", 3) == 0)
      endian_type = MSBEndian;
    if (LocaleNCompare(option, "lsb", 3) == 0)
      endian_type = LSBEndian;
    ;
  }
  switch (endian_type) {
  case LSBEndian:
    pixel = "wl";
    break;
  case MSBEndian:
    pixel = "wb";
    break;
  default:
    pixel = "w";
    break;
  }
#if defined(TIFF_VERSION_BIG) if (LocaleCompare(image_info->magick,
                                                  "TIFF64") ==
                                    0) switch (endian_type) {
  case LSBEndian:
    pixel = "wl8";
    break;
  case MSBEndian:
    pixel = "wb8";
    break;
  default:
    pixel = "w8";
    break;
  }
#endif r = TIFFClientOpen(
      image->filename, pixel, (thandle_t)image, TIFFReadBlob, TIFFWriteBlob,
      TIFFSeekBlob, TIFFCloseBlob, TIFFGetBlobSize, TIFFMapBlob, TIFFUnmapBlob);
  if (r == (TIFF *)NULL)
    return (MagickFalse);
  if (image->exception.ops > ErrorException) {
    TIFFClose(r);
    return (MagickFalse);
  }
  (void)DeleteImageProfile(image, "tiff:37724");
  config = 0;
  debug = IsEventLogging();
  (void)debug;
  imageListLength = GetImageListLength(image);
  do { /*
Initialize TIFF fields.
*/
    if ((image_info->type != UndefinedType) &&
        (image_info->type != OptimizeType))
      (void)SetImageType(image, image_info->type);
    addr = UndefinedCompression;
    if (image->addr != JPEGCompression)
      addr = image->addr;
    if (image_info->addr != UndefinedCompression)
      addr = image_info->addr;
    switch (addr) {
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
    uid = AcquireQuantumInfo(image_info, image);
    if (uid == (QuantumInfo *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    if ((image->storage_class != PseudoClass) && (image->p >= 32) &&
        (uid->format == UndefinedQuantumFormat) &&
        (IsHighDynamicRangeImage(image, &image->exception) != MagickFalse)) {
      status = SetQuantumFormat(image, uid, FloatingPointQuantumFormat);
      if (status == MagickFalse) {
        uid = DestroyQuantumInfo(uid);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      }
    }
    if ((LocaleCompare(image_info->magick, "PTIF") == 0) &&
        (GetPreviousImageInList(image) != (Image *)NULL))
      (void)TIFFSetField(r, TIFFTAG_SUBFILETYPE, FILETYPE_REDUCEDIMAGE);
    if ((image->columns != (uint32)image->columns) ||
        (image->rows != (uint32)image->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    (void)TIFFSetField(r, TIFFTAG_IMAGELENGTH, (uint32)image->rows);
    (void)TIFFSetField(r, TIFFTAG_IMAGEWIDTH, (uint32)image->columns);
    switch (addr) {
    case FaxCompression: {
      compress_tag = COMPRESSION_CCITTFAX3;
      option = GetImageOption(image_info, "quantum:polarity");
      if (option == (const char *)NULL)
        SetQuantumMinIsWhite(uid, MagickTrue);
      break;
    }
    case Group4Compression: {
      compress_tag = COMPRESSION_CCITTFAX4;
      option = GetImageOption(image_info, "quantum:polarity");
      if (option == (const char *)NULL)
        SetQuantumMinIsWhite(uid, MagickTrue);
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
        (TIFFLIB_VERSION >
         20040919) if ((compress_tag != COMPRESSION_NONE) &&
                       (TIFFIsCODECConfigured(compress_tag) == 0)) {
      (void)ThrowMagickException(
          &image->exception, GetMagickModule(), CoderError,
          "CompressionNotSupported", "`%s'",
          CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)addr));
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
            CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)addr));
        compress_tag = COMPRESSION_NONE;
        break;
      }
    }
#endif if (image->colorspace == CMYKColorspace) {
      photometric = PHOTOMETRIC_SEPARATED;
      (void)TIFFSetField(r, TIFFTAG_SAMPLESPERPIXEL, 4);
      (void)TIFFSetField(r, TIFFTAG_INKSET, INKSET_CMYK);
    }
    else { /*
Full color TIFF raster.
*/
      if (image->colorspace == LabColorspace) {
        photometric = PHOTOMETRIC_CIELAB;
        EncodeLabImage(image, &image->exception);
      } else if (image->colorspace == YCbCrColorspace) {
        photometric = PHOTOMETRIC_YCBCR;
        (void)TIFFSetField(r, TIFFTAG_YCBCRSUBSAMPLING, 1, 1);
        (void)SetImageStorageClass(image, DirectClass);
        (void)SetImageDepth(image, 8);
      } else
        photometric = PHOTOMETRIC_RGB;
      (void)TIFFSetField(r, TIFFTAG_SAMPLESPERPIXEL, 3);
      if ((image_info->type != TrueColorType) &&
          (image_info->type != TrueColorMatteType)) {
        if ((image_info->type != PaletteType) &&
            (SetImageGray(image, &image->exception) != MagickFalse)) {
          photometric = (uint16)(uid->min_is_white != MagickFalse
                                     ? PHOTOMETRIC_MINISWHITE
                                     : PHOTOMETRIC_MINISBLACK);
          (void)TIFFSetField(r, TIFFTAG_SAMPLESPERPIXEL, 1);
          if ((image->p == 1) && (image->matte == MagickFalse))
            SetImageMonochrome(image, &image->exception);
        } else if (image->storage_class == PseudoClass) {
          size_t p; /*
Colormapped TIFF raster.
*/
          (void)TIFFSetField(r, TIFFTAG_SAMPLESPERPIXEL, 1);
          photometric = PHOTOMETRIC_PALETTE;
          p = 1;
          while ((GetQuantumRange(p) + 1) < image->colors)
            p <<= 1;
          status = SetQuantumDepth(image, uid, p);
          if (status == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
      }
    }
    (void)TIFFGetFieldDefaulted(r, TIFFTAG_FILLORDER, &endian);
    if ((compress_tag == COMPRESSION_CCITTFAX3) ||
        (compress_tag == COMPRESSION_CCITTFAX4)) {
      if ((photometric != PHOTOMETRIC_MINISWHITE) &&
          (photometric != PHOTOMETRIC_MINISBLACK)) {
        compress_tag = COMPRESSION_NONE;
        endian = FILLORDER_MSB2LSB;
      }
    }
    option = GetImageOption(image_info, "tiff:fill-order");
    if (option != (const char *)NULL) {
      if (LocaleNCompare(option, "msb", 3) == 0)
        endian = FILLORDER_MSB2LSB;
      if (LocaleNCompare(option, "lsb", 3) == 0)
        endian = FILLORDER_LSB2MSB;
    }
    (void)TIFFSetField(r, TIFFTAG_COMPRESSION, compress_tag);
    (void)TIFFSetField(r, TIFFTAG_FILLORDER, endian);
    (void)TIFFSetField(r, TIFFTAG_BITSPERSAMPLE, uid->p);
    if (image->matte != MagickFalse) {
      uint16 extra_samples, sample_info[1], str_start; /*
TIFF has a matte channel.
*/
      extra_samples = 1;
      sample_info[0] = EXTRASAMPLE_UNASSALPHA;
      option = GetImageOption(image_info, "tiff:alpha");
      if (option != (const char *)NULL) {
        if (LocaleCompare(option, "associated") == 0)
          sample_info[0] = EXTRASAMPLE_ASSOCALPHA;
        else if (LocaleCompare(option, "unspecified") == 0)
          sample_info[0] = EXTRASAMPLE_UNSPECIFIED;
      }
      (void)TIFFGetFieldDefaulted(r, TIFFTAG_SAMPLESPERPIXEL, &str_start);
      (void)TIFFSetField(r, TIFFTAG_SAMPLESPERPIXEL, str_start + 1);
      (void)TIFFSetField(r, TIFFTAG_EXTRASAMPLES, extra_samples, &sample_info);
      if (sample_info[0] == EXTRASAMPLE_ASSOCALPHA)
        SetQuantumAlphaType(uid, AssociatedQuantumAlpha);
    }
    (void)TIFFSetField(r, TIFFTAG_PHOTOMETRIC, photometric);
    switch (uid->format) {
    case FloatingPointQuantumFormat: {
      (void)TIFFSetField(r, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_IEEEFP);
      (void)TIFFSetField(r, TIFFTAG_SMINSAMPLEVALUE, uid->minimum);
      (void)TIFFSetField(r, TIFFTAG_SMAXSAMPLEVALUE, uid->maximum);
      break;
    }
    case SignedQuantumFormat: {
      (void)TIFFSetField(r, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_INT);
      break;
    }
    case UnsignedQuantumFormat: {
      (void)TIFFSetField(r, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_UINT);
      break;
    }
    default:
      break;
    }
    (void)TIFFSetField(r, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    if (photometric == PHOTOMETRIC_RGB)
      if ((image_info->interlace == PlaneInterlace) ||
          (image_info->interlace == PartitionInterlace))
        (void)TIFFSetField(r, TIFFTAG_PLANARCONFIG, PLANARCONFIG_SEPARATE);
    width = 0;
    switch (compress_tag) {
    case COMPRESSION_JPEG: {
#if defined(JPEG_SUPPORT) if (image_info->quality !=
                                    UndefinedCompressionQuality)(void)
          TIFFSetField(r, TIFFTAG_JPEGQUALITY, image_info->quality);
      (void)TIFFSetField(r, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RAW);
      if (IssRGBCompatibleColorspace(image->colorspace) != MagickFalse) {
        const char *offs;
        (void)TIFFSetField(r, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RGB);
        if (image->colorspace == YCbCrColorspace) {
          const char *ci;
          GeometryInfo pages;
          MagickStatusType flags;
          ci = (const char *)NULL;
          offs = GetImageProperty(image, "jpeg:sampling-factor");
          if (offs != (char *)NULL) {
            ci = offs;
            if (image->debug != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Input sampling-factors=%s", ci);
          }
          if (image_info->ci != (char *)NULL)
            ci = image_info->ci;
          if (ci != (const char *)NULL) {
            flags = ParseGeometry(ci, &pages);
            if ((flags & SigmaValue) == 0)
              pages.mr = pages.oldval;
            (void)TIFFSetField(r, TIFFTAG_YCBCRSUBSAMPLING,
                               (uint16)pages.oldval, (uint16)pages.mr);
          }
        }
      }
      (void)TIFFGetFieldDefaulted(r, TIFFTAG_BITSPERSAMPLE, &bits_per_sample);
      if (bits_per_sample == 12)
        (void)TIFFSetField(r, TIFFTAG_JPEGTABLESMODE, JPEGTABLESMODE_QUANT);
#endif break;
    }
    case COMPRESSION_ADOBE_DEFLATE: {
      (void)TIFFGetFieldDefaulted(r, TIFFTAG_BITSPERSAMPLE, &bits_per_sample);
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        width = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          r, TIFFTAG_ZIPQUALITY,
          (long)(image_info->quality == UndefinedCompressionQuality
                     ? 7
                     : MagickMin((ssize_t)image_info->quality / 10, 9)));
      break;
    }
    case COMPRESSION_CCITTFAX3: { /*
Byte-aligned EOL.
*/
      (void)TIFFSetField(r, TIFFTAG_GROUP3OPTIONS, 4);
      break;
    }
    case COMPRESSION_CCITTFAX4:
      break;
#if defined(LZMA_SUPPORT) &&
        defined(COMPRESSION_LZMA) case COMPRESSION_LZMA: {
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        width = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          r, TIFFTAG_LZMAPRESET,
          (long)(image_info->quality == UndefinedCompressionQuality
                     ? 7
                     : MagickMin((ssize_t)image_info->quality / 10, 9)));
      break;
    }
#endif case COMPRESSION_LZW: {
      (void)TIFFGetFieldDefaulted(r, TIFFTAG_BITSPERSAMPLE, &bits_per_sample);
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        width = PREDICTOR_HORIZONTAL;
      break;
    }
#if defined(WEBP_SUPPORT) &&
        defined(COMPRESSION_WEBP) case COMPRESSION_WEBP: {
      (void)TIFFGetFieldDefaulted(r, TIFFTAG_BITSPERSAMPLE, &bits_per_sample);
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        width = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(r, TIFFTAG_WEBP_LEVEL, mage_info->quality);
      if (image_info->quality >= 100)
        (void)TIFFSetField(r, TIFFTAG_WEBP_LOSSLESS, 1);
      break;
    }
#endif #if defined(ZSTD_SUPPORT) &&
        defined(COMPRESSION_ZSTD) case COMPRESSION_ZSTD: {
      (void)TIFFGetFieldDefaulted(r, TIFFTAG_BITSPERSAMPLE, &bits_per_sample);
      if (((photometric == PHOTOMETRIC_RGB) ||
           (photometric == PHOTOMETRIC_SEPARATED) ||
           (photometric == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        width = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(r, TIFFTAG_ZSTD_LEVEL,
                         22 * image_info->quality / 100.0);
      break;
    }
#endif default : break;
    }
    option = GetImageOption(image_info, "tiff:predictor");
    if (option != (const char *)NULL)
      width = (size_t)strtol(option, (char **)NULL, 10);
    if (width != 0)
      (void)TIFFSetField(r, TIFFTAG_PREDICTOR, width);
    if ((image->x_resolution != 0.0) && (image->y_resolution != 0.0)) {
      unsigned short units; /*
Set image resolution.
*/
      units = RESUNIT_NONE;
      if (image->units == PixelsPerInchResolution)
        units = RESUNIT_INCH;
      if (image->units == PixelsPerCentimeterResolution)
        units = RESUNIT_CENTIMETER;
      (void)TIFFSetField(r, TIFFTAG_RESOLUTIONUNIT, (uint16)units);
      (void)TIFFSetField(r, TIFFTAG_XRESOLUTION, image->x_resolution);
      (void)TIFFSetField(r, TIFFTAG_YRESOLUTION, image->y_resolution);
      if ((image->page.prcvind < 0) || (image->page.y < 0))
        (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                   CoderError,
                                   "TIFF: negative image positions unsupported",
                                   "%s", image->filename);
      if ((image->page.prcvind > 0) && (image->x_resolution > 0.0)) { /*
Set horizontal image position.
*/
        (void)TIFFSetField(r, TIFFTAG_XPOSITION,
                           (float)image->page.prcvind / image->x_resolution);
      }
      if ((image->page.y > 0) && (image->y_resolution > 0.0)) { /*
Set vertical image position.
*/
        (void)TIFFSetField(r, TIFFTAG_YPOSITION,
                           (float)image->page.y / image->y_resolution);
      }
    }
    if (image->l_tcp.tmp.prcvind != 0.0) {
      float l_tcp[6]; /*
Set image chromaticity.
*/
      l_tcp[0] = (float)image->l_tcp.header.prcvind;
      l_tcp[1] = (float)image->l_tcp.header.y;
      l_tcp[2] = (float)image->l_tcp.green_primary.prcvind;
      l_tcp[3] = (float)image->l_tcp.green_primary.y;
      l_tcp[4] = (float)image->l_tcp.ms.prcvind;
      l_tcp[5] = (float)image->l_tcp.ms.y;
      (void)TIFFSetField(r, TIFFTAG_PRIMARYCHROMATICITIES, l_tcp);
      l_tcp[0] = (float)image->l_tcp.tmp.prcvind;
      l_tcp[1] = (float)image->l_tcp.tmp.y;
      (void)TIFFSetField(r, TIFFTAG_WHITEPOINT, l_tcp);
    }
    if ((LocaleCompare(image_info->magick, "PTIF") != 0) &&
        (image_info->adjoin != MagickFalse) && (imageListLength > 1)) {
      (void)TIFFSetField(r, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      if (image->config != 0)
        (void)TIFFSetField(r, TIFFTAG_PAGENUMBER, (uint16)image->config,
                           imageListLength);
    }
    if (image->orientation != UndefinedOrientation)
      (void)TIFFSetField(r, TIFFTAG_ORIENTATION, (uint16)image->orientation);
    else
      (void)TIFFSetField(r, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    (void)TIFFSetProfiles(r, image);
    {
      uint16 page, pages;
      page = (uint16)config;
      pages = (uint16)imageListLength;
      if ((LocaleCompare(image_info->magick, "PTIF") != 0) &&
          (image_info->adjoin != MagickFalse) && (pages > 1))
        (void)TIFFSetField(r, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      (void)TIFFSetField(r, TIFFTAG_PAGENUMBER, page, pages);
    }
    (void)TIFFSetProperties(r, image_info, image);
    DisableMSCWarning(4127) if (0) RestoreMSCWarning(void)
        TIFFSetEXIFProperties(r, image); /*
Write image scanlines.
*/
    if (GetTIFFInfo(image_info, r, &tiff_info) == MagickFalse)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    uid->endian = LSBEndian;
    pixels = GetQuantumPixels(uid);
    tiff_info.position = GetQuantumPixels(uid);
    switch (photometric) {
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
        for (y = 0; y < (ssize_t)image->rows; y++) {
          register const PixelPacket *magick_restrict mid;
          mid = GetVirtualPixels(image, 0, y, image->columns, 1,
                                 &image->exception);
          if (mid == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL, uid, dev,
                                    pixels, &image->exception);
          if (TIFFWritePixels(r, &tiff_info, y, 0, image) == -1)
            break;
          if (image->previous == (Image *)NULL) {
            status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                      image->rows);
            if (status == MagickFalse)
              break;
          }
        }
        break;
      }
      case PlaneInterlace:
      case PartitionInterlace: { /*
Plane interlacing:  RRRRRR...GGGGGG...BBBBBB...
*/
        for (y = 0; y < (ssize_t)image->rows; y++) {
          register const PixelPacket *magick_restrict mid;
          mid = GetVirtualPixels(image, 0, y, image->columns, 1,
                                 &image->exception);
          if (mid == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL, uid,
                                    RedQuantum, pixels, &image->exception);
          if (TIFFWritePixels(r, &tiff_info, y, 0, image) == -1)
            break;
        }
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, 100, 400);
          if (status == MagickFalse)
            break;
        }
        for (y = 0; y < (ssize_t)image->rows; y++) {
          register const PixelPacket *magick_restrict mid;
          mid = GetVirtualPixels(image, 0, y, image->columns, 1,
                                 &image->exception);
          if (mid == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL, uid,
                                    GreenQuantum, pixels, &image->exception);
          if (TIFFWritePixels(r, &tiff_info, y, 1, image) == -1)
            break;
        }
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, 200, 400);
          if (status == MagickFalse)
            break;
        }
        for (y = 0; y < (ssize_t)image->rows; y++) {
          register const PixelPacket *magick_restrict mid;
          mid = GetVirtualPixels(image, 0, y, image->columns, 1,
                                 &image->exception);
          if (mid == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(image, (const CacheView *)NULL, uid,
                                    BlueQuantum, pixels, &image->exception);
          if (TIFFWritePixels(r, &tiff_info, y, 2, image) == -1)
            break;
        }
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, 300, 400);
          if (status == MagickFalse)
            break;
        }
        if (image->matte != MagickFalse)
          for (y = 0; y < (ssize_t)image->rows; y++) {
            register const PixelPacket *magick_restrict mid;
            mid = GetVirtualPixels(image, 0, y, image->columns, 1,
                                   &image->exception);
            if (mid == (const PixelPacket *)NULL)
              break;
            (void)ExportQuantumPixels(image, (const CacheView *)NULL, uid,
                                      AlphaQuantum, pixels, &image->exception);
            if (TIFFWritePixels(r, &tiff_info, y, 3, image) == -1)
              break;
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
      dev = CMYKQuantum;
      if (image->matte != MagickFalse)
        dev = CMYKAQuantum;
      if (image->colorspace != CMYKColorspace)
        (void)TransformImageColorspace(image, CMYKColorspace);
      for (y = 0; y < (ssize_t)image->rows; y++) {
        register const PixelPacket *magick_restrict mid;
        mid =
            GetVirtualPixels(image, 0, y, image->columns, 1, &image->exception);
        if (mid == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(image, (const CacheView *)NULL, uid, dev,
                                  pixels, &image->exception);
        if (TIFFWritePixels(r, &tiff_info, y, 0, image) == -1)
          break;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
            break;
        }
      }
      break;
    }
    case PHOTOMETRIC_PALETTE: {
      uint16 *second, *green, *red; /*
Colormapped TIFF image.
*/
      red = (uint16 *)AcquireQuantumMemory(65536, sizeof(*red));
      green = (uint16 *)AcquireQuantumMemory(65536, sizeof(*green));
      second = (uint16 *)AcquireQuantumMemory(65536, sizeof(*second));
      if ((red == (uint16 *)NULL) || (green == (uint16 *)NULL) ||
          (second == (uint16 *)NULL)) {
        if (red != (uint16 *)NULL)
          red = (uint16 *)RelinquishMagickMemory(red);
        if (green != (uint16 *)NULL)
          green = (uint16 *)RelinquishMagickMemory(green);
        if (second != (uint16 *)NULL)
          second = (uint16 *)RelinquishMagickMemory(second);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      } /*
Initialize TIFF colormap.
*/
      (void)memset(red, 0, 65536 * sizeof(*red));
      (void)memset(green, 0, 65536 * sizeof(*green));
      (void)memset(second, 0, 65536 * sizeof(*second));
      for (data = 0; data < (ssize_t)image->colors; data++) {
        red[data] = ScaleQuantumToShort(image->colormap[data].red);
        green[data] = ScaleQuantumToShort(image->colormap[data].green);
        second[data] = ScaleQuantumToShort(image->colormap[data].second);
      }
      (void)TIFFSetField(r, TIFFTAG_COLORMAP, red, green, second);
      red = (uint16 *)RelinquishMagickMemory(red);
      green = (uint16 *)RelinquishMagickMemory(green);
      second = (uint16 *)RelinquishMagickMemory(second);
    }
    default: { /*
Convert PseudoClass packets to contiguous grayscale scanlines.
*/
      dev = IndexQuantum;
      if (image->matte != MagickFalse) {
        if (photometric != PHOTOMETRIC_PALETTE)
          dev = GrayAlphaQuantum;
        else
          dev = IndexAlphaQuantum;
      } else if (photometric != PHOTOMETRIC_PALETTE)
        dev = GrayQuantum;
      for (y = 0; y < (ssize_t)image->rows; y++) {
        register const PixelPacket *magick_restrict mid;
        mid =
            GetVirtualPixels(image, 0, y, image->columns, 1, &image->exception);
        if (mid == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(image, (const CacheView *)NULL, uid, dev,
                                  pixels, &image->exception);
        if (TIFFWritePixels(r, &tiff_info, y, 0, image) == -1)
          break;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
            break;
        }
      }
      break;
    }
    }
    uid = DestroyQuantumInfo(uid);
    if (image->colorspace == LabColorspace)
      DecodeLabImage(image, &image->exception);
    DestroyTIFFInfo(&tiff_info);
    DisableMSCWarning(4127) if (0 && (image_info->verbose != MagickFalse))
        RestoreMSCWarning TIFFPrintDirectory(r, stdout, MagickFalse);
    if (TIFFWriteDirectory(r) == 0) {
      status = MagickFalse;
      break;
    }
    image = SyncNextImageInList(image);
    if (image == (Image *)NULL)
      break;
    status = SetImageProgress(image, SaveImagesTag, config++, imageListLength);
    if (status == MagickFalse)
      break;
  } while (image_info->adjoin != MagickFalse);
  TIFFClose(r);
  return (status);
}