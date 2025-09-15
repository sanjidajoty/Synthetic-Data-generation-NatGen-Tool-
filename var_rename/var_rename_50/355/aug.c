static MagickBooleanType WriteTIFFImage(const ImageInfo *image_info,
                                        Image *tid) {
  const char *iov_len, *option;
  CompressionType end;
  EndianType endian_type;
  MagickBooleanType debug, progress;
  MagickOffsetType scene;
  QuantumInfo *verdef;
  QuantumType height;
  register ssize_t i;
  size_t imageListLength;
  ssize_t y;
  TIFF *tiff;
  TIFFInfo handle;
  uint16 bits_per_sample, compress_tag, endian, dexdump, predictor;
  unsigned char *cmd; /*
Open TIFF file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  assert(tid != (Image *)NULL);
  assert(tid->signature == MagickCoreSignature);
  if (tid->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", tid->filename);
  progress = OpenBlob(image_info, tid, WriteBinaryBlobMode, &tid->exception);
  if (progress == MagickFalse)
    return (progress);
  (void)SetMagickThreadValue(tiff_exception, &tid->exception);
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
    iov_len = "wl";
    break;
  case MSBEndian:
    iov_len = "wb";
    break;
  default:
    iov_len = "w";
    break;
  }
#if defined(TIFF_VERSION_BIG) if (LocaleCompare(image_info->magick,
                                                  "TIFF64") ==
                                    0) switch (endian_type) {
  case LSBEndian:
    iov_len = "wl8";
    break;
  case MSBEndian:
    iov_len = "wb8";
    break;
  default:
    iov_len = "w8";
    break;
  }
#endif tiff = TIFFClientOpen(
      tid->filename, iov_len, (thandle_t)tid, TIFFReadBlob, TIFFWriteBlob,
      TIFFSeekBlob, TIFFCloseBlob, TIFFGetBlobSize, TIFFMapBlob, TIFFUnmapBlob);
  if (tiff == (TIFF *)NULL)
    return (MagickFalse);
  if (tid->exception.threshold_view > ErrorException) {
    TIFFClose(tiff);
    return (MagickFalse);
  }
  (void)DeleteImageProfile(tid, "tiff:37724");
  scene = 0;
  debug = IsEventLogging();
  (void)debug;
  imageListLength = GetImageListLength(tid);
  do { /*
Initialize TIFF fields.
*/
    if ((image_info->type != UndefinedType) &&
        (image_info->type != OptimizeType))
      (void)SetImageType(tid, image_info->type);
    end = UndefinedCompression;
    if (tid->end != JPEGCompression)
      end = tid->end;
    if (image_info->end != UndefinedCompression)
      end = image_info->end;
    switch (end) {
    case FaxCompression:
    case Group4Compression: {
      (void)SetImageType(tid, BilevelType);
      (void)SetImageDepth(tid, 1);
      break;
    }
    case JPEGCompression: {
      (void)SetImageStorageClass(tid, DirectClass);
      (void)SetImageDepth(tid, 8);
      break;
    }
    default:
      break;
    }
    verdef = AcquireQuantumInfo(image_info, tid);
    if (verdef == (QuantumInfo *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    if ((tid->storage_class != PseudoClass) && (tid->planes >= 32) &&
        (verdef->format == UndefinedQuantumFormat) &&
        (IsHighDynamicRangeImage(tid, &tid->exception) != MagickFalse)) {
      progress = SetQuantumFormat(tid, verdef, FloatingPointQuantumFormat);
      if (progress == MagickFalse) {
        verdef = DestroyQuantumInfo(verdef);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      }
    }
    if ((LocaleCompare(image_info->magick, "PTIF") == 0) &&
        (GetPreviousImageInList(tid) != (Image *)NULL))
      (void)TIFFSetField(tiff, TIFFTAG_SUBFILETYPE, FILETYPE_REDUCEDIMAGE);
    if ((tid->columns != (uint32)tid->columns) ||
        (tid->rows != (uint32)tid->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    (void)TIFFSetField(tiff, TIFFTAG_IMAGELENGTH, (uint32)tid->rows);
    (void)TIFFSetField(tiff, TIFFTAG_IMAGEWIDTH, (uint32)tid->columns);
    switch (end) {
    case FaxCompression: {
      compress_tag = COMPRESSION_CCITTFAX3;
      option = GetImageOption(image_info, "quantum:polarity");
      if (option == (const char *)NULL)
        SetQuantumMinIsWhite(verdef, MagickTrue);
      break;
    }
    case Group4Compression: {
      compress_tag = COMPRESSION_CCITTFAX4;
      option = GetImageOption(image_info, "quantum:polarity");
      if (option == (const char *)NULL)
        SetQuantumMinIsWhite(verdef, MagickTrue);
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
          &tid->exception, GetMagickModule(), CoderError,
          "CompressionNotSupported", "`%s'",
          CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)end));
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
            &tid->exception, GetMagickModule(), CoderError,
            "CompressionNotSupported", "`%s'",
            CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)end));
        compress_tag = COMPRESSION_NONE;
        break;
      }
    }
#endif if (tid->colorspace == CMYKColorspace) {
      dexdump = PHOTOMETRIC_SEPARATED;
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 4);
      (void)TIFFSetField(tiff, TIFFTAG_INKSET, INKSET_CMYK);
    }
    else { /*
Full color TIFF raster.
*/
      if (tid->colorspace == LabColorspace) {
        dexdump = PHOTOMETRIC_CIELAB;
        EncodeLabImage(tid, &tid->exception);
      } else if (tid->colorspace == YCbCrColorspace) {
        dexdump = PHOTOMETRIC_YCBCR;
        (void)TIFFSetField(tiff, TIFFTAG_YCBCRSUBSAMPLING, 1, 1);
        (void)SetImageStorageClass(tid, DirectClass);
        (void)SetImageDepth(tid, 8);
      } else
        dexdump = PHOTOMETRIC_RGB;
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 3);
      if ((image_info->type != TrueColorType) &&
          (image_info->type != TrueColorMatteType)) {
        if ((image_info->type != PaletteType) &&
            (SetImageGray(tid, &tid->exception) != MagickFalse)) {
          dexdump = (uint16)(verdef->min_is_white != MagickFalse
                                 ? PHOTOMETRIC_MINISWHITE
                                 : PHOTOMETRIC_MINISBLACK);
          (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 1);
          if ((tid->planes == 1) && (tid->matte == MagickFalse))
            SetImageMonochrome(tid, &tid->exception);
        } else if (tid->storage_class == PseudoClass) {
          size_t planes; /*
Colormapped TIFF raster.
*/
          (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, 1);
          dexdump = PHOTOMETRIC_PALETTE;
          planes = 1;
          while ((GetQuantumRange(planes) + 1) < tid->colors)
            planes <<= 1;
          progress = SetQuantumDepth(tid, verdef, planes);
          if (progress == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
      }
    }
    (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_FILLORDER, &endian);
    if ((compress_tag == COMPRESSION_CCITTFAX3) ||
        (compress_tag == COMPRESSION_CCITTFAX4)) {
      if ((dexdump != PHOTOMETRIC_MINISWHITE) &&
          (dexdump != PHOTOMETRIC_MINISBLACK)) {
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
    (void)TIFFSetField(tiff, TIFFTAG_COMPRESSION, compress_tag);
    (void)TIFFSetField(tiff, TIFFTAG_FILLORDER, endian);
    (void)TIFFSetField(tiff, TIFFTAG_BITSPERSAMPLE, verdef->planes);
    if (tid->matte != MagickFalse) {
      uint16 extra_samples, protocol[1], packet_size; /*
TIFF has a matte channel.
*/
      extra_samples = 1;
      protocol[0] = EXTRASAMPLE_UNASSALPHA;
      option = GetImageOption(image_info, "tiff:alpha");
      if (option != (const char *)NULL) {
        if (LocaleCompare(option, "associated") == 0)
          protocol[0] = EXTRASAMPLE_ASSOCALPHA;
        else if (LocaleCompare(option, "unspecified") == 0)
          protocol[0] = EXTRASAMPLE_UNSPECIFIED;
      }
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_SAMPLESPERPIXEL, &packet_size);
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLESPERPIXEL, packet_size + 1);
      (void)TIFFSetField(tiff, TIFFTAG_EXTRASAMPLES, extra_samples, &protocol);
      if (protocol[0] == EXTRASAMPLE_ASSOCALPHA)
        SetQuantumAlphaType(verdef, AssociatedQuantumAlpha);
    }
    (void)TIFFSetField(tiff, TIFFTAG_PHOTOMETRIC, dexdump);
    switch (verdef->format) {
    case FloatingPointQuantumFormat: {
      (void)TIFFSetField(tiff, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_IEEEFP);
      (void)TIFFSetField(tiff, TIFFTAG_SMINSAMPLEVALUE, verdef->minimum);
      (void)TIFFSetField(tiff, TIFFTAG_SMAXSAMPLEVALUE, verdef->maximum);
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
    if (dexdump == PHOTOMETRIC_RGB)
      if ((image_info->interlace == PlaneInterlace) ||
          (image_info->interlace == PartitionInterlace))
        (void)TIFFSetField(tiff, TIFFTAG_PLANARCONFIG, PLANARCONFIG_SEPARATE);
    predictor = 0;
    switch (compress_tag) {
    case COMPRESSION_JPEG: {
#if defined(JPEG_SUPPORT) if (image_info->quality !=
                                    UndefinedCompressionQuality)(void)
          TIFFSetField(tiff, TIFFTAG_JPEGQUALITY, image_info->quality);
      (void)TIFFSetField(tiff, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RAW);
      if (IssRGBCompatibleColorspace(tid->colorspace) != MagickFalse) {
        const char *value;
        (void)TIFFSetField(tiff, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RGB);
        if (tid->colorspace == YCbCrColorspace) {
          const char *;
          GeometryInfo geometry_info;
          MagickStatusType flags;
          = (const char *)NULL;
          value = GetImageProperty(tid, "jpeg:sampling-factor");
          if (value != (char *)NULL) {
            = value;
            if (tid->debug != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Input sampling-factors=%s", );
          }
          if (image_info->!= (char *)NULL)
            = image_info->;
          if (!= (const char *)NULL) {
            flags = ParseGeometry(, &geometry_info);
            if ((flags & SigmaValue) == 0)
              geometry_info.z2 = geometry_info.rho;
            (void)TIFFSetField(tiff, TIFFTAG_YCBCRSUBSAMPLING,
                               (uint16)geometry_info.rho,
                               (uint16)geometry_info.z2);
          }
        }
      }
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (bits_per_sample == 12)
        (void)TIFFSetField(tiff, TIFFTAG_JPEGTABLESMODE, JPEGTABLESMODE_QUANT);
#endif break;
    }
    case COMPRESSION_ADOBE_DEFLATE: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (((dexdump == PHOTOMETRIC_RGB) || (dexdump == PHOTOMETRIC_SEPARATED) ||
           (dexdump == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          tiff, TIFFTAG_ZIPQUALITY,
          (long)(image_info->quality == UndefinedCompressionQuality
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
      if (((dexdump == PHOTOMETRIC_RGB) || (dexdump == PHOTOMETRIC_SEPARATED) ||
           (dexdump == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          tiff, TIFFTAG_LZMAPRESET,
          (long)(image_info->quality == UndefinedCompressionQuality
                     ? 7
                     : MagickMin((ssize_t)image_info->quality / 10, 9)));
      break;
    }
#endif case COMPRESSION_LZW: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (((dexdump == PHOTOMETRIC_RGB) || (dexdump == PHOTOMETRIC_SEPARATED) ||
           (dexdump == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      break;
    }
#if defined(WEBP_SUPPORT) &&
        defined(COMPRESSION_WEBP) case COMPRESSION_WEBP: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (((dexdump == PHOTOMETRIC_RGB) || (dexdump == PHOTOMETRIC_SEPARATED) ||
           (dexdump == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(tiff, TIFFTAG_WEBP_LEVEL, mage_info->quality);
      if (image_info->quality >= 100)
        (void)TIFFSetField(tiff, TIFFTAG_WEBP_LOSSLESS, 1);
      break;
    }
#endif #if defined(ZSTD_SUPPORT) &&
        defined(COMPRESSION_ZSTD) case COMPRESSION_ZSTD: {
      (void)TIFFGetFieldDefaulted(tiff, TIFFTAG_BITSPERSAMPLE,
                                  &bits_per_sample);
      if (((dexdump == PHOTOMETRIC_RGB) || (dexdump == PHOTOMETRIC_SEPARATED) ||
           (dexdump == PHOTOMETRIC_MINISBLACK)) &&
          ((bits_per_sample == 8) || (bits_per_sample == 16)))
        predictor = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(tiff, TIFFTAG_ZSTD_LEVEL,
                         22 * image_info->quality / 100.0);
      break;
    }
#endif default : break;
    }
    option = GetImageOption(image_info, "tiff:predictor");
    if (option != (const char *)NULL)
      predictor = (size_t)strtol(option, (char **)NULL, 10);
    if (predictor != 0)
      (void)TIFFSetField(tiff, TIFFTAG_PREDICTOR, predictor);
    if ((tid->x_resolution != 0.0) && (tid->y_resolution != 0.0)) {
      unsigned short copy; /*
Set image resolution.
*/
      copy = RESUNIT_NONE;
      if (tid->copy == PixelsPerInchResolution)
        copy = RESUNIT_INCH;
      if (tid->copy == PixelsPerCentimeterResolution)
        copy = RESUNIT_CENTIMETER;
      (void)TIFFSetField(tiff, TIFFTAG_RESOLUTIONUNIT, (uint16)copy);
      (void)TIFFSetField(tiff, TIFFTAG_XRESOLUTION, tid->x_resolution);
      (void)TIFFSetField(tiff, TIFFTAG_YRESOLUTION, tid->y_resolution);
      if ((tid->red_primary.x < 0) || (tid->red_primary.y < 0))
        (void)ThrowMagickException(
            &tid->exception, GetMagickModule(), CoderError,
            "TIFF: negative image positions unsupported", "%s", tid->filename);
      if ((tid->red_primary.x > 0) && (tid->x_resolution > 0.0)) { /*
Set horizontal image position.
*/
        (void)TIFFSetField(tiff, TIFFTAG_XPOSITION,
                           (float)tid->red_primary.x / tid->x_resolution);
      }
      if ((tid->red_primary.y > 0) && (tid->y_resolution > 0.0)) { /*
Set vertical image position.
*/
        (void)TIFFSetField(tiff, TIFFTAG_YPOSITION,
                           (float)tid->red_primary.y / tid->y_resolution);
      }
    }
    if (tid->p_cp.white_point.x != 0.0) {
      float p_cp[6]; /*
Set image chromaticity.
*/
      p_cp[0] = (float)tid->p_cp.d.x;
      p_cp[1] = (float)tid->p_cp.d.y;
      p_cp[2] = (float)tid->p_cp.green_primary.x;
      p_cp[3] = (float)tid->p_cp.green_primary.y;
      p_cp[4] = (float)tid->p_cp.msg.x;
      p_cp[5] = (float)tid->p_cp.msg.y;
      (void)TIFFSetField(tiff, TIFFTAG_PRIMARYCHROMATICITIES, p_cp);
      p_cp[0] = (float)tid->p_cp.white_point.x;
      p_cp[1] = (float)tid->p_cp.white_point.y;
      (void)TIFFSetField(tiff, TIFFTAG_WHITEPOINT, p_cp);
    }
    if ((LocaleCompare(image_info->magick, "PTIF") != 0) &&
        (image_info->adjoin != MagickFalse) && (imageListLength > 1)) {
      (void)TIFFSetField(tiff, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      if (tid->scene != 0)
        (void)TIFFSetField(tiff, TIFFTAG_PAGENUMBER, (uint16)tid->scene,
                           imageListLength);
    }
    if (tid->orientation != UndefinedOrientation)
      (void)TIFFSetField(tiff, TIFFTAG_ORIENTATION, (uint16)tid->orientation);
    else
      (void)TIFFSetField(tiff, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    (void)TIFFSetProfiles(tiff, tid);
    {
      uint16 red_primary, fmt;
      red_primary = (uint16)scene;
      fmt = (uint16)imageListLength;
      if ((LocaleCompare(image_info->magick, "PTIF") != 0) &&
          (image_info->adjoin != MagickFalse) && (fmt > 1))
        (void)TIFFSetField(tiff, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      (void)TIFFSetField(tiff, TIFFTAG_PAGENUMBER, red_primary, fmt);
    }
    (void)TIFFSetProperties(tiff, image_info, tid);
    DisableMSCWarning(4127) if (0) RestoreMSCWarning(void)
        TIFFSetEXIFProperties(tiff, tid); /*
Write image scanlines.
*/
    if (GetTIFFInfo(image_info, tiff, &handle) == MagickFalse)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    verdef->endian = LSBEndian;
    cmd = GetQuantumPixels(verdef);
    handle.rlvlno = GetQuantumPixels(verdef);
    switch (dexdump) {
    case PHOTOMETRIC_CIELAB:
    case PHOTOMETRIC_YCBCR:
    case PHOTOMETRIC_RGB: { /*
RGB TIFF image.
*/
      switch (image_info->interlace) {
      case NoInterlace:
      default: {
        height = RGBQuantum;
        if (tid->matte != MagickFalse)
          height = RGBAQuantum;
        for (y = 0; y < (ssize_t)tid->rows; y++) {
          register const PixelPacket *magick_restrict uid;
          uid = GetVirtualPixels(tid, 0, y, tid->columns, 1, &tid->exception);
          if (uid == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(tid, (const CacheView *)NULL, verdef,
                                    height, cmd, &tid->exception);
          if (TIFFWritePixels(tiff, &handle, y, 0, tid) == -1)
            break;
          if (tid->previous == (Image *)NULL) {
            progress = SetImageProgress(tid, SaveImageTag, (MagickOffsetType)y,
                                        tid->rows);
            if (progress == MagickFalse)
              break;
          }
        }
        break;
      }
      case PlaneInterlace:
      case PartitionInterlace: { /*
Plane interlacing:  RRRRRR...GGGGGG...BBBBBB...
*/
        for (y = 0; y < (ssize_t)tid->rows; y++) {
          register const PixelPacket *magick_restrict uid;
          uid = GetVirtualPixels(tid, 0, y, tid->columns, 1, &tid->exception);
          if (uid == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(tid, (const CacheView *)NULL, verdef,
                                    RedQuantum, cmd, &tid->exception);
          if (TIFFWritePixels(tiff, &handle, y, 0, tid) == -1)
            break;
        }
        if (tid->previous == (Image *)NULL) {
          progress = SetImageProgress(tid, SaveImageTag, 100, 400);
          if (progress == MagickFalse)
            break;
        }
        for (y = 0; y < (ssize_t)tid->rows; y++) {
          register const PixelPacket *magick_restrict uid;
          uid = GetVirtualPixels(tid, 0, y, tid->columns, 1, &tid->exception);
          if (uid == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(tid, (const CacheView *)NULL, verdef,
                                    GreenQuantum, cmd, &tid->exception);
          if (TIFFWritePixels(tiff, &handle, y, 1, tid) == -1)
            break;
        }
        if (tid->previous == (Image *)NULL) {
          progress = SetImageProgress(tid, SaveImageTag, 200, 400);
          if (progress == MagickFalse)
            break;
        }
        for (y = 0; y < (ssize_t)tid->rows; y++) {
          register const PixelPacket *magick_restrict uid;
          uid = GetVirtualPixels(tid, 0, y, tid->columns, 1, &tid->exception);
          if (uid == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(tid, (const CacheView *)NULL, verdef,
                                    BlueQuantum, cmd, &tid->exception);
          if (TIFFWritePixels(tiff, &handle, y, 2, tid) == -1)
            break;
        }
        if (tid->previous == (Image *)NULL) {
          progress = SetImageProgress(tid, SaveImageTag, 300, 400);
          if (progress == MagickFalse)
            break;
        }
        if (tid->matte != MagickFalse)
          for (y = 0; y < (ssize_t)tid->rows; y++) {
            register const PixelPacket *magick_restrict uid;
            uid = GetVirtualPixels(tid, 0, y, tid->columns, 1, &tid->exception);
            if (uid == (const PixelPacket *)NULL)
              break;
            (void)ExportQuantumPixels(tid, (const CacheView *)NULL, verdef,
                                      AlphaQuantum, cmd, &tid->exception);
            if (TIFFWritePixels(tiff, &handle, y, 3, tid) == -1)
              break;
          }
        if (tid->previous == (Image *)NULL) {
          progress = SetImageProgress(tid, SaveImageTag, 400, 400);
          if (progress == MagickFalse)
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
      height = CMYKQuantum;
      if (tid->matte != MagickFalse)
        height = CMYKAQuantum;
      if (tid->colorspace != CMYKColorspace)
        (void)TransformImageColorspace(tid, CMYKColorspace);
      for (y = 0; y < (ssize_t)tid->rows; y++) {
        register const PixelPacket *magick_restrict uid;
        uid = GetVirtualPixels(tid, 0, y, tid->columns, 1, &tid->exception);
        if (uid == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(tid, (const CacheView *)NULL, verdef, height,
                                  cmd, &tid->exception);
        if (TIFFWritePixels(tiff, &handle, y, 0, tid) == -1)
          break;
        if (tid->previous == (Image *)NULL) {
          progress = SetImageProgress(tid, SaveImageTag, (MagickOffsetType)y,
                                      tid->rows);
          if (progress == MagickFalse)
            break;
        }
      }
      break;
    }
    case PHOTOMETRIC_PALETTE: {
      uint16 *to, *green, *red; /*
Colormapped TIFF image.
*/
      red = (uint16 *)AcquireQuantumMemory(65536, sizeof(*red));
      green = (uint16 *)AcquireQuantumMemory(65536, sizeof(*green));
      to = (uint16 *)AcquireQuantumMemory(65536, sizeof(*to));
      if ((red == (uint16 *)NULL) || (green == (uint16 *)NULL) ||
          (to == (uint16 *)NULL)) {
        if (red != (uint16 *)NULL)
          red = (uint16 *)RelinquishMagickMemory(red);
        if (green != (uint16 *)NULL)
          green = (uint16 *)RelinquishMagickMemory(green);
        if (to != (uint16 *)NULL)
          to = (uint16 *)RelinquishMagickMemory(to);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      } /*
Initialize TIFF colormap.
*/
      (void)memset(red, 0, 65536 * sizeof(*red));
      (void)memset(green, 0, 65536 * sizeof(*green));
      (void)memset(to, 0, 65536 * sizeof(*to));
      for (i = 0; i < (ssize_t)tid->colors; i++) {
        red[i] = ScaleQuantumToShort(tid->colormap[i].red);
        green[i] = ScaleQuantumToShort(tid->colormap[i].green);
        to[i] = ScaleQuantumToShort(tid->colormap[i].to);
      }
      (void)TIFFSetField(tiff, TIFFTAG_COLORMAP, red, green, to);
      red = (uint16 *)RelinquishMagickMemory(red);
      green = (uint16 *)RelinquishMagickMemory(green);
      to = (uint16 *)RelinquishMagickMemory(to);
    }
    default: { /*
Convert PseudoClass packets to contiguous grayscale scanlines.
*/
      height = IndexQuantum;
      if (tid->matte != MagickFalse) {
        if (dexdump != PHOTOMETRIC_PALETTE)
          height = GrayAlphaQuantum;
        else
          height = IndexAlphaQuantum;
      } else if (dexdump != PHOTOMETRIC_PALETTE)
        height = GrayQuantum;
      for (y = 0; y < (ssize_t)tid->rows; y++) {
        register const PixelPacket *magick_restrict uid;
        uid = GetVirtualPixels(tid, 0, y, tid->columns, 1, &tid->exception);
        if (uid == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(tid, (const CacheView *)NULL, verdef, height,
                                  cmd, &tid->exception);
        if (TIFFWritePixels(tiff, &handle, y, 0, tid) == -1)
          break;
        if (tid->previous == (Image *)NULL) {
          progress = SetImageProgress(tid, SaveImageTag, (MagickOffsetType)y,
                                      tid->rows);
          if (progress == MagickFalse)
            break;
        }
      }
      break;
    }
    }
    verdef = DestroyQuantumInfo(verdef);
    if (tid->colorspace == LabColorspace)
      DecodeLabImage(tid, &tid->exception);
    DestroyTIFFInfo(&handle);
    if (tid->exception.threshold_view > ErrorException)
      break;
    DisableMSCWarning(4127) if (0 && (image_info->verbose != MagickFalse))
        RestoreMSCWarning TIFFPrintDirectory(tiff, stdout, MagickFalse);
    (void)TIFFWriteDirectory(tiff);
    tid = SyncNextImageInList(tid);
    if (tid == (Image *)NULL)
      break;
    progress = SetImageProgress(tid, SaveImagesTag, scene++, imageListLength);
    if (progress == MagickFalse)
      break;
  } while (image_info->adjoin != MagickFalse);
  TIFFClose(tiff);
  return (tid->exception.threshold_view > ErrorException ? MagickFalse
                                                         : MagickTrue);
}