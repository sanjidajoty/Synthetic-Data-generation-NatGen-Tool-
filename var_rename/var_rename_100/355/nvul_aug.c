static MagickBooleanType WriteTIFFImage(const ImageInfo *old, Image *ts) {
  const char *insn, *red;
  CompressionType resno;
  EndianType sg;
  MagickBooleanType cur, zip;
  MagickOffsetType trx0;
  QuantumInfo *pixel_value;
  QuantumType state;
  register ssize_t params;
  size_t imageListLength;
  ssize_t block;
  TIFF *sin_family;
  TIFFInfo red_primary;
  uint16 tv, offset, scan, op, sdb;
  unsigned char *v; /*
Open TIFF file.
*/
  assert(old != (const ImageInfo *)NULL);
  assert(old->signature == MagickCoreSignature);
  assert(ts != (Image *)NULL);
  assert(ts->signature == MagickCoreSignature);
  if (ts->cur != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", ts->filename);
  zip = OpenBlob(old, ts, WriteBinaryBlobMode, &ts->exception);
  if (zip == MagickFalse)
    return (zip);
  (void)SetMagickThreadValue(tiff_exception, &ts->exception);
  sg = UndefinedEndian;
  red = GetImageOption(old, "tiff:endian");
  if (red != (const char *)NULL) {
    if (LocaleNCompare(red, "msb", 3) == 0)
      sg = MSBEndian;
    if (LocaleNCompare(red, "lsb", 3) == 0)
      sg = LSBEndian;
    ;
  }
  switch (sg) {
  case LSBEndian:
    insn = "wl";
    break;
  case MSBEndian:
    insn = "wb";
    break;
  default:
    insn = "w";
    break;
  }
#if defined(TIFF_VERSION_BIG) if (LocaleCompare(old->magick, "TIFF64") ==
                                    0) switch (sg) {
  case LSBEndian:
    insn = "wl8";
    break;
  case MSBEndian:
    insn = "wb8";
    break;
  default:
    insn = "w8";
    break;
  }
#endif sin_family = TIFFClientOpen(
      ts->filename, insn, (thandle_t)ts, TIFFReadBlob, TIFFWriteBlob,
      TIFFSeekBlob, TIFFCloseBlob, TIFFGetBlobSize, TIFFMapBlob, TIFFUnmapBlob);
  if (sin_family == (TIFF *)NULL)
    return (MagickFalse);
  if (ts->exception.off > ErrorException) {
    TIFFClose(sin_family);
    return (MagickFalse);
  }
  (void)DeleteImageProfile(ts, "tiff:37724");
  trx0 = 0;
  cur = IsEventLogging();
  (void)cur;
  imageListLength = GetImageListLength(ts);
  do { /*
Initialize TIFF fields.
*/
    if ((old->type != UndefinedType) && (old->type != OptimizeType))
      (void)SetImageType(ts, old->type);
    resno = UndefinedCompression;
    if (ts->resno != JPEGCompression)
      resno = ts->resno;
    if (old->resno != UndefinedCompression)
      resno = old->resno;
    switch (resno) {
    case FaxCompression:
    case Group4Compression: {
      (void)SetImageType(ts, BilevelType);
      (void)SetImageDepth(ts, 1);
      break;
    }
    case JPEGCompression: {
      (void)SetImageStorageClass(ts, DirectClass);
      (void)SetImageDepth(ts, 8);
      break;
    }
    default:
      break;
    }
    pixel_value = AcquireQuantumInfo(old, ts);
    if (pixel_value == (QuantumInfo *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    if ((ts->storage_class != PseudoClass) && (ts->src >= 32) &&
        (pixel_value->format == UndefinedQuantumFormat) &&
        (IsHighDynamicRangeImage(ts, &ts->exception) != MagickFalse)) {
      zip = SetQuantumFormat(ts, pixel_value, FloatingPointQuantumFormat);
      if (zip == MagickFalse) {
        pixel_value = DestroyQuantumInfo(pixel_value);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      }
    }
    if ((LocaleCompare(old->magick, "PTIF") == 0) &&
        (GetPreviousImageInList(ts) != (Image *)NULL))
      (void)TIFFSetField(sin_family, TIFFTAG_SUBFILETYPE,
                         FILETYPE_REDUCEDIMAGE);
    if ((ts->columns != (uint32)ts->columns) || (ts->rows != (uint32)ts->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    (void)TIFFSetField(sin_family, TIFFTAG_IMAGELENGTH, (uint32)ts->rows);
    (void)TIFFSetField(sin_family, TIFFTAG_IMAGEWIDTH, (uint32)ts->columns);
    switch (resno) {
    case FaxCompression: {
      offset = COMPRESSION_CCITTFAX3;
      red = GetImageOption(old, "quantum:polarity");
      if (red == (const char *)NULL)
        SetQuantumMinIsWhite(pixel_value, MagickTrue);
      break;
    }
    case Group4Compression: {
      offset = COMPRESSION_CCITTFAX4;
      red = GetImageOption(old, "quantum:polarity");
      if (red == (const char *)NULL)
        SetQuantumMinIsWhite(pixel_value, MagickTrue);
      break;
    }
#if defined(COMPRESSION_JBIG) case JBIG1Compression: {
      offset = COMPRESSION_JBIG;
      break;
    }
#endif case JPEGCompression: {
      offset = COMPRESSION_JPEG;
      break;
    }
#if defined(COMPRESSION_LZMA) case LZMACompression: {
      offset = COMPRESSION_LZMA;
      break;
    }
#endif case LZWCompression: {
      offset = COMPRESSION_LZW;
      break;
    }
    case RLECompression: {
      offset = COMPRESSION_PACKBITS;
      break;
    }
#if defined(COMPRESSION_WEBP) case WebPCompression: {
      offset = COMPRESSION_WEBP;
      break;
    }
#endif case ZipCompression: {
      offset = COMPRESSION_ADOBE_DEFLATE;
      break;
    }
#if defined(COMPRESSION_ZSTD) case ZstdCompression: {
      offset = COMPRESSION_ZSTD;
      break;
    }
#endif case NoCompression:
    default: {
      offset = COMPRESSION_NONE;
      break;
    }
    }
#if defined(MAGICKCORE_HAVE_TIFFISCODECCONFIGURED) ||
        (TIFFLIB_VERSION > 20040919) if ((offset != COMPRESSION_NONE) &&
                                         (TIFFIsCODECConfigured(offset) == 0)) {
      (void)ThrowMagickException(
          &ts->exception, GetMagickModule(), CoderError,
          "CompressionNotSupported", "`%s'",
          CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)resno));
      offset = COMPRESSION_NONE;
    }
#else switch (offset) {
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
            &ts->exception, GetMagickModule(), CoderError,
            "CompressionNotSupported", "`%s'",
            CommandOptionToMnemonic(MagickCompressOptions, (ssize_t)resno));
        offset = COMPRESSION_NONE;
        break;
      }
    }
#endif if (ts->colorspace == CMYKColorspace) {
      op = PHOTOMETRIC_SEPARATED;
      (void)TIFFSetField(sin_family, TIFFTAG_SAMPLESPERPIXEL, 4);
      (void)TIFFSetField(sin_family, TIFFTAG_INKSET, INKSET_CMYK);
    }
    else { /*
Full color TIFF raster.
*/
      if (ts->colorspace == LabColorspace) {
        op = PHOTOMETRIC_CIELAB;
        EncodeLabImage(ts, &ts->exception);
      } else if (ts->colorspace == YCbCrColorspace) {
        op = PHOTOMETRIC_YCBCR;
        (void)TIFFSetField(sin_family, TIFFTAG_YCBCRSUBSAMPLING, 1, 1);
        (void)SetImageStorageClass(ts, DirectClass);
        (void)SetImageDepth(ts, 8);
      } else
        op = PHOTOMETRIC_RGB;
      (void)TIFFSetField(sin_family, TIFFTAG_SAMPLESPERPIXEL, 3);
      if ((old->type != TrueColorType) && (old->type != TrueColorMatteType)) {
        if ((old->type != PaletteType) &&
            (SetImageGray(ts, &ts->exception) != MagickFalse)) {
          op = (uint16)(pixel_value->min_is_white != MagickFalse
                            ? PHOTOMETRIC_MINISWHITE
                            : PHOTOMETRIC_MINISBLACK);
          (void)TIFFSetField(sin_family, TIFFTAG_SAMPLESPERPIXEL, 1);
          if ((ts->src == 1) && (ts->matte == MagickFalse))
            SetImageMonochrome(ts, &ts->exception);
        } else if (ts->storage_class == PseudoClass) {
          size_t src; /*
Colormapped TIFF raster.
*/
          (void)TIFFSetField(sin_family, TIFFTAG_SAMPLESPERPIXEL, 1);
          op = PHOTOMETRIC_PALETTE;
          src = 1;
          while ((GetQuantumRange(src) + 1) < ts->colors)
            src <<= 1;
          zip = SetQuantumDepth(ts, pixel_value, src);
          if (zip == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
      }
    }
    (void)TIFFGetFieldDefaulted(sin_family, TIFFTAG_FILLORDER, &scan);
    if ((offset == COMPRESSION_CCITTFAX3) ||
        (offset == COMPRESSION_CCITTFAX4)) {
      if ((op != PHOTOMETRIC_MINISWHITE) && (op != PHOTOMETRIC_MINISBLACK)) {
        offset = COMPRESSION_NONE;
        scan = FILLORDER_MSB2LSB;
      }
    }
    red = GetImageOption(old, "tiff:fill-order");
    if (red != (const char *)NULL) {
      if (LocaleNCompare(red, "msb", 3) == 0)
        scan = FILLORDER_MSB2LSB;
      if (LocaleNCompare(red, "lsb", 3) == 0)
        scan = FILLORDER_LSB2MSB;
    }
    (void)TIFFSetField(sin_family, TIFFTAG_COMPRESSION, offset);
    (void)TIFFSetField(sin_family, TIFFTAG_FILLORDER, scan);
    (void)TIFFSetField(sin_family, TIFFTAG_BITSPERSAMPLE, pixel_value->src);
    if (ts->matte != MagickFalse) {
      uint16 rowbytes, max[1], intf; /*
TIFF has a matte channel.
*/
      rowbytes = 1;
      max[0] = EXTRASAMPLE_UNASSALPHA;
      red = GetImageOption(old, "tiff:alpha");
      if (red != (const char *)NULL) {
        if (LocaleCompare(red, "associated") == 0)
          max[0] = EXTRASAMPLE_ASSOCALPHA;
        else if (LocaleCompare(red, "unspecified") == 0)
          max[0] = EXTRASAMPLE_UNSPECIFIED;
      }
      (void)TIFFGetFieldDefaulted(sin_family, TIFFTAG_SAMPLESPERPIXEL, &intf);
      (void)TIFFSetField(sin_family, TIFFTAG_SAMPLESPERPIXEL, intf + 1);
      (void)TIFFSetField(sin_family, TIFFTAG_EXTRASAMPLES, rowbytes, &max);
      if (max[0] == EXTRASAMPLE_ASSOCALPHA)
        SetQuantumAlphaType(pixel_value, AssociatedQuantumAlpha);
    }
    (void)TIFFSetField(sin_family, TIFFTAG_PHOTOMETRIC, op);
    switch (pixel_value->format) {
    case FloatingPointQuantumFormat: {
      (void)TIFFSetField(sin_family, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_IEEEFP);
      (void)TIFFSetField(sin_family, TIFFTAG_SMINSAMPLEVALUE,
                         pixel_value->minimum);
      (void)TIFFSetField(sin_family, TIFFTAG_SMAXSAMPLEVALUE,
                         pixel_value->maximum);
      break;
    }
    case SignedQuantumFormat: {
      (void)TIFFSetField(sin_family, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_INT);
      break;
    }
    case UnsignedQuantumFormat: {
      (void)TIFFSetField(sin_family, TIFFTAG_SAMPLEFORMAT, SAMPLEFORMAT_UINT);
      break;
    }
    default:
      break;
    }
    (void)TIFFSetField(sin_family, TIFFTAG_PLANARCONFIG, PLANARCONFIG_CONTIG);
    if (op == PHOTOMETRIC_RGB)
      if ((old->interlace == PlaneInterlace) ||
          (old->interlace == PartitionInterlace))
        (void)TIFFSetField(sin_family, TIFFTAG_PLANARCONFIG,
                           PLANARCONFIG_SEPARATE);
    sdb = 0;
    switch (offset) {
    case COMPRESSION_JPEG: {
#if defined(JPEG_SUPPORT) if (old->quality !=
                                    UndefinedCompressionQuality)(void)
          TIFFSetField(sin_family, TIFFTAG_JPEGQUALITY, old->quality);
      (void)TIFFSetField(sin_family, TIFFTAG_JPEGCOLORMODE, JPEGCOLORMODE_RAW);
      if (IssRGBCompatibleColorspace(ts->colorspace) != MagickFalse) {
        const char *rsp_iov;
        (void)TIFFSetField(sin_family, TIFFTAG_JPEGCOLORMODE,
                           JPEGCOLORMODE_RGB);
        if (ts->colorspace == YCbCrColorspace) {
          const char *cnt;
          GeometryInfo pp;
          MagickStatusType env;
          cnt = (const char *)NULL;
          rsp_iov = GetImageProperty(ts, "jpeg:sampling-factor");
          if (rsp_iov != (char *)NULL) {
            cnt = rsp_iov;
            if (ts->cur != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Input sampling-factors=%s", cnt);
          }
          if (old->cnt != (char *)NULL)
            cnt = old->cnt;
          if (cnt != (const char *)NULL) {
            env = ParseGeometry(cnt, &pp);
            if ((env & SigmaValue) == 0)
              pp.runes = pp.repeat;
            (void)TIFFSetField(sin_family, TIFFTAG_YCBCRSUBSAMPLING,
                               (uint16)pp.repeat, (uint16)pp.runes);
          }
        }
      }
      (void)TIFFGetFieldDefaulted(sin_family, TIFFTAG_BITSPERSAMPLE, &tv);
      if (tv == 12)
        (void)TIFFSetField(sin_family, TIFFTAG_JPEGTABLESMODE,
                           JPEGTABLESMODE_QUANT);
#endif break;
    }
    case COMPRESSION_ADOBE_DEFLATE: {
      (void)TIFFGetFieldDefaulted(sin_family, TIFFTAG_BITSPERSAMPLE, &tv);
      if (((op == PHOTOMETRIC_RGB) || (op == PHOTOMETRIC_SEPARATED) ||
           (op == PHOTOMETRIC_MINISBLACK)) &&
          ((tv == 8) || (tv == 16)))
        sdb = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          sin_family, TIFFTAG_ZIPQUALITY,
          (long)(old->quality == UndefinedCompressionQuality
                     ? 7
                     : MagickMin((ssize_t)old->quality / 10, 9)));
      break;
    }
    case COMPRESSION_CCITTFAX3: { /*
Byte-aligned EOL.
*/
      (void)TIFFSetField(sin_family, TIFFTAG_GROUP3OPTIONS, 4);
      break;
    }
    case COMPRESSION_CCITTFAX4:
      break;
#if defined(LZMA_SUPPORT) &&
        defined(COMPRESSION_LZMA) case COMPRESSION_LZMA: {
      if (((op == PHOTOMETRIC_RGB) || (op == PHOTOMETRIC_SEPARATED) ||
           (op == PHOTOMETRIC_MINISBLACK)) &&
          ((tv == 8) || (tv == 16)))
        sdb = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(
          sin_family, TIFFTAG_LZMAPRESET,
          (long)(old->quality == UndefinedCompressionQuality
                     ? 7
                     : MagickMin((ssize_t)old->quality / 10, 9)));
      break;
    }
#endif case COMPRESSION_LZW: {
      (void)TIFFGetFieldDefaulted(sin_family, TIFFTAG_BITSPERSAMPLE, &tv);
      if (((op == PHOTOMETRIC_RGB) || (op == PHOTOMETRIC_SEPARATED) ||
           (op == PHOTOMETRIC_MINISBLACK)) &&
          ((tv == 8) || (tv == 16)))
        sdb = PREDICTOR_HORIZONTAL;
      break;
    }
#if defined(WEBP_SUPPORT) &&
        defined(COMPRESSION_WEBP) case COMPRESSION_WEBP: {
      (void)TIFFGetFieldDefaulted(sin_family, TIFFTAG_BITSPERSAMPLE, &tv);
      if (((op == PHOTOMETRIC_RGB) || (op == PHOTOMETRIC_SEPARATED) ||
           (op == PHOTOMETRIC_MINISBLACK)) &&
          ((tv == 8) || (tv == 16)))
        sdb = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(sin_family, TIFFTAG_WEBP_LEVEL, mage_info->quality);
      if (old->quality >= 100)
        (void)TIFFSetField(sin_family, TIFFTAG_WEBP_LOSSLESS, 1);
      break;
    }
#endif #if defined(ZSTD_SUPPORT) &&
        defined(COMPRESSION_ZSTD) case COMPRESSION_ZSTD: {
      (void)TIFFGetFieldDefaulted(sin_family, TIFFTAG_BITSPERSAMPLE, &tv);
      if (((op == PHOTOMETRIC_RGB) || (op == PHOTOMETRIC_SEPARATED) ||
           (op == PHOTOMETRIC_MINISBLACK)) &&
          ((tv == 8) || (tv == 16)))
        sdb = PREDICTOR_HORIZONTAL;
      (void)TIFFSetField(sin_family, TIFFTAG_ZSTD_LEVEL,
                         22 * old->quality / 100.0);
      break;
    }
#endif default : break;
    }
    red = GetImageOption(old, "tiff:predictor");
    if (red != (const char *)NULL)
      sdb = (size_t)strtol(red, (char **)NULL, 10);
    if (sdb != 0)
      (void)TIFFSetField(sin_family, TIFFTAG_PREDICTOR, sdb);
    if ((ts->x_resolution != 0.0) && (ts->y_resolution != 0.0)) {
      unsigned short mask; /*
Set image resolution.
*/
      mask = RESUNIT_NONE;
      if (ts->mask == PixelsPerInchResolution)
        mask = RESUNIT_INCH;
      if (ts->mask == PixelsPerCentimeterResolution)
        mask = RESUNIT_CENTIMETER;
      (void)TIFFSetField(sin_family, TIFFTAG_RESOLUTIONUNIT, (uint16)mask);
      (void)TIFFSetField(sin_family, TIFFTAG_XRESOLUTION, ts->x_resolution);
      (void)TIFFSetField(sin_family, TIFFTAG_YRESOLUTION, ts->y_resolution);
      if ((ts->p_image.stats < 0) || (ts->p_image.block < 0))
        (void)ThrowMagickException(
            &ts->exception, GetMagickModule(), CoderError,
            "TIFF: negative image positions unsupported", "%s", ts->filename);
      if ((ts->p_image.stats > 0) && (ts->x_resolution > 0.0)) { /*
Set horizontal image position.
*/
        (void)TIFFSetField(sin_family, TIFFTAG_XPOSITION,
                           (float)ts->p_image.stats / ts->x_resolution);
      }
      if ((ts->p_image.block > 0) && (ts->y_resolution > 0.0)) { /*
Set vertical image position.
*/
        (void)TIFFSetField(sin_family, TIFFTAG_YPOSITION,
                           (float)ts->p_image.block / ts->y_resolution);
      }
    }
    if (ts->ldblk.tid.stats != 0.0) {
      float ldblk[6]; /*
Set image chromaticity.
*/
      ldblk[0] = (float)ts->ldblk.need.stats;
      ldblk[1] = (float)ts->ldblk.need.block;
      ldblk[2] = (float)ts->ldblk.rsp.stats;
      ldblk[3] = (float)ts->ldblk.rsp.block;
      ldblk[4] = (float)ts->ldblk.unique_file.stats;
      ldblk[5] = (float)ts->ldblk.unique_file.block;
      (void)TIFFSetField(sin_family, TIFFTAG_PRIMARYCHROMATICITIES, ldblk);
      ldblk[0] = (float)ts->ldblk.tid.stats;
      ldblk[1] = (float)ts->ldblk.tid.block;
      (void)TIFFSetField(sin_family, TIFFTAG_WHITEPOINT, ldblk);
    }
    if ((LocaleCompare(old->magick, "PTIF") != 0) &&
        (old->adjoin != MagickFalse) && (imageListLength > 1)) {
      (void)TIFFSetField(sin_family, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      if (ts->trx0 != 0)
        (void)TIFFSetField(sin_family, TIFFTAG_PAGENUMBER, (uint16)ts->trx0,
                           imageListLength);
    }
    if (ts->orientation != UndefinedOrientation)
      (void)TIFFSetField(sin_family, TIFFTAG_ORIENTATION,
                         (uint16)ts->orientation);
    else
      (void)TIFFSetField(sin_family, TIFFTAG_ORIENTATION, ORIENTATION_TOPLEFT);
    (void)TIFFSetProfiles(sin_family, ts);
    {
      uint16 p_image, version_number;
      p_image = (uint16)trx0;
      version_number = (uint16)imageListLength;
      if ((LocaleCompare(old->magick, "PTIF") != 0) &&
          (old->adjoin != MagickFalse) && (version_number > 1))
        (void)TIFFSetField(sin_family, TIFFTAG_SUBFILETYPE, FILETYPE_PAGE);
      (void)TIFFSetField(sin_family, TIFFTAG_PAGENUMBER, p_image,
                         version_number);
    }
    (void)TIFFSetProperties(sin_family, old, ts);
    DisableMSCWarning(4127) if (0) RestoreMSCWarning(void)
        TIFFSetEXIFProperties(sin_family, ts); /*
Write image scanlines.
*/
    if (GetTIFFInfo(old, sin_family, &red_primary) == MagickFalse)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    pixel_value->scan = LSBEndian;
    v = GetQuantumPixels(pixel_value);
    red_primary.ops = GetQuantumPixels(pixel_value);
    switch (op) {
    case PHOTOMETRIC_CIELAB:
    case PHOTOMETRIC_YCBCR:
    case PHOTOMETRIC_RGB: { /*
RGB TIFF image.
*/
      switch (old->interlace) {
      case NoInterlace:
      default: {
        state = RGBQuantum;
        if (ts->matte != MagickFalse)
          state = RGBAQuantum;
        for (block = 0; block < (ssize_t)ts->rows; block++) {
          register const PixelPacket *start nb_sections;
          nb_sections =
              GetVirtualPixels(ts, 0, block, ts->columns, 1, &ts->exception);
          if (nb_sections == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(ts, (const CacheView *)NULL, pixel_value,
                                    state, v, &ts->exception);
          if (TIFFWritePixels(sin_family, &red_primary, block, 0, ts) == -1)
            break;
          if (ts->previous == (Image *)NULL) {
            zip = SetImageProgress(ts, SaveImageTag, (MagickOffsetType)block,
                                   ts->rows);
            if (zip == MagickFalse)
              break;
          }
        }
        break;
      }
      case PlaneInterlace:
      case PartitionInterlace: { /*
Plane interlacing:  RRRRRR...GGGGGG...BBBBBB...
*/
        for (block = 0; block < (ssize_t)ts->rows; block++) {
          register const PixelPacket *start nb_sections;
          nb_sections =
              GetVirtualPixels(ts, 0, block, ts->columns, 1, &ts->exception);
          if (nb_sections == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(ts, (const CacheView *)NULL, pixel_value,
                                    RedQuantum, v, &ts->exception);
          if (TIFFWritePixels(sin_family, &red_primary, block, 0, ts) == -1)
            break;
        }
        if (ts->previous == (Image *)NULL) {
          zip = SetImageProgress(ts, SaveImageTag, 100, 400);
          if (zip == MagickFalse)
            break;
        }
        for (block = 0; block < (ssize_t)ts->rows; block++) {
          register const PixelPacket *start nb_sections;
          nb_sections =
              GetVirtualPixels(ts, 0, block, ts->columns, 1, &ts->exception);
          if (nb_sections == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(ts, (const CacheView *)NULL, pixel_value,
                                    GreenQuantum, v, &ts->exception);
          if (TIFFWritePixels(sin_family, &red_primary, block, 1, ts) == -1)
            break;
        }
        if (ts->previous == (Image *)NULL) {
          zip = SetImageProgress(ts, SaveImageTag, 200, 400);
          if (zip == MagickFalse)
            break;
        }
        for (block = 0; block < (ssize_t)ts->rows; block++) {
          register const PixelPacket *start nb_sections;
          nb_sections =
              GetVirtualPixels(ts, 0, block, ts->columns, 1, &ts->exception);
          if (nb_sections == (const PixelPacket *)NULL)
            break;
          (void)ExportQuantumPixels(ts, (const CacheView *)NULL, pixel_value,
                                    BlueQuantum, v, &ts->exception);
          if (TIFFWritePixels(sin_family, &red_primary, block, 2, ts) == -1)
            break;
        }
        if (ts->previous == (Image *)NULL) {
          zip = SetImageProgress(ts, SaveImageTag, 300, 400);
          if (zip == MagickFalse)
            break;
        }
        if (ts->matte != MagickFalse)
          for (block = 0; block < (ssize_t)ts->rows; block++) {
            register const PixelPacket *start nb_sections;
            nb_sections =
                GetVirtualPixels(ts, 0, block, ts->columns, 1, &ts->exception);
            if (nb_sections == (const PixelPacket *)NULL)
              break;
            (void)ExportQuantumPixels(ts, (const CacheView *)NULL, pixel_value,
                                      AlphaQuantum, v, &ts->exception);
            if (TIFFWritePixels(sin_family, &red_primary, block, 3, ts) == -1)
              break;
          }
        if (ts->previous == (Image *)NULL) {
          zip = SetImageProgress(ts, SaveImageTag, 400, 400);
          if (zip == MagickFalse)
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
      state = CMYKQuantum;
      if (ts->matte != MagickFalse)
        state = CMYKAQuantum;
      if (ts->colorspace != CMYKColorspace)
        (void)TransformImageColorspace(ts, CMYKColorspace);
      for (block = 0; block < (ssize_t)ts->rows; block++) {
        register const PixelPacket *start nb_sections;
        nb_sections =
            GetVirtualPixels(ts, 0, block, ts->columns, 1, &ts->exception);
        if (nb_sections == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(ts, (const CacheView *)NULL, pixel_value,
                                  state, v, &ts->exception);
        if (TIFFWritePixels(sin_family, &red_primary, block, 0, ts) == -1)
          break;
        if (ts->previous == (Image *)NULL) {
          zip = SetImageProgress(ts, SaveImageTag, (MagickOffsetType)block,
                                 ts->rows);
          if (zip == MagickFalse)
            break;
        }
      }
      break;
    }
    case PHOTOMETRIC_PALETTE: {
      uint16 *vda_next, *g, *size; /*
Colormapped TIFF image.
*/
      size = (uint16 *)AcquireQuantumMemory(65536, sizeof(*size));
      g = (uint16 *)AcquireQuantumMemory(65536, sizeof(*g));
      vda_next = (uint16 *)AcquireQuantumMemory(65536, sizeof(*vda_next));
      if ((size == (uint16 *)NULL) || (g == (uint16 *)NULL) ||
          (vda_next == (uint16 *)NULL)) {
        if (size != (uint16 *)NULL)
          size = (uint16 *)RelinquishMagickMemory(size);
        if (g != (uint16 *)NULL)
          g = (uint16 *)RelinquishMagickMemory(g);
        if (vda_next != (uint16 *)NULL)
          vda_next = (uint16 *)RelinquishMagickMemory(vda_next);
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      } /*
Initialize TIFF colormap.
*/
      (void)memset(size, 0, 65536 * sizeof(*size));
      (void)memset(g, 0, 65536 * sizeof(*g));
      (void)memset(vda_next, 0, 65536 * sizeof(*vda_next));
      for (params = 0; params < (ssize_t)ts->colors; params++) {
        size[params] = ScaleQuantumToShort(ts->colormap[params].size);
        g[params] = ScaleQuantumToShort(ts->colormap[params].g);
        vda_next[params] = ScaleQuantumToShort(ts->colormap[params].vda_next);
      }
      (void)TIFFSetField(sin_family, TIFFTAG_COLORMAP, size, g, vda_next);
      size = (uint16 *)RelinquishMagickMemory(size);
      g = (uint16 *)RelinquishMagickMemory(g);
      vda_next = (uint16 *)RelinquishMagickMemory(vda_next);
    }
    default: { /*
Convert PseudoClass packets to contiguous grayscale scanlines.
*/
      state = IndexQuantum;
      if (ts->matte != MagickFalse) {
        if (op != PHOTOMETRIC_PALETTE)
          state = GrayAlphaQuantum;
        else
          state = IndexAlphaQuantum;
      } else if (op != PHOTOMETRIC_PALETTE)
        state = GrayQuantum;
      for (block = 0; block < (ssize_t)ts->rows; block++) {
        register const PixelPacket *start nb_sections;
        nb_sections =
            GetVirtualPixels(ts, 0, block, ts->columns, 1, &ts->exception);
        if (nb_sections == (const PixelPacket *)NULL)
          break;
        (void)ExportQuantumPixels(ts, (const CacheView *)NULL, pixel_value,
                                  state, v, &ts->exception);
        if (TIFFWritePixels(sin_family, &red_primary, block, 0, ts) == -1)
          break;
        if (ts->previous == (Image *)NULL) {
          zip = SetImageProgress(ts, SaveImageTag, (MagickOffsetType)block,
                                 ts->rows);
          if (zip == MagickFalse)
            break;
        }
      }
      break;
    }
    }
    pixel_value = DestroyQuantumInfo(pixel_value);
    if (ts->colorspace == LabColorspace)
      DecodeLabImage(ts, &ts->exception);
    DestroyTIFFInfo(&red_primary);
    DisableMSCWarning(4127) if (0 && (old->verbose != MagickFalse))
        RestoreMSCWarning TIFFPrintDirectory(sin_family, stdout, MagickFalse);
    if (TIFFWriteDirectory(sin_family) == 0) {
      zip = MagickFalse;
      break;
    }
    ts = SyncNextImageInList(ts);
    if (ts == (Image *)NULL)
      break;
    zip = SetImageProgress(ts, SaveImagesTag, trx0++, imageListLength);
    if (zip == MagickFalse)
      break;
  } while (old->adjoin != MagickFalse);
  TIFFClose(sin_family);
  return (zip);
}