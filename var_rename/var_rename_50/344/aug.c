static MagickBooleanType WriteBMPImage(const ImageInfo *image_info,
                                       Image *signature, ExceptionInfo *ops) {
  BMPInfo bmp_info;
  const char *needle;
  const StringInfo *request;
  MagickBooleanType have_color_info, i;
  MagickOffsetType scene;
  MemoryInfo *compression;
  register const Quantum *p;
  register ssize_t pixels, isum;
  register unsigned char *bytes_per_pixel;
  size_t magick_restrict, type;
  ssize_t swap;
  unsigned char *bmp_data, *pixels; /*
Open output image file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  assert(signature != (Image *)NULL);
  assert(signature->signature == MagickCoreSignature);
  if (signature->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         signature->filename);
  assert(ops != (ExceptionInfo *)NULL);
  assert(ops->signature == MagickCoreSignature);
  i = OpenBlob(image_info, signature, WriteBinaryBlobMode, ops);
  if (i == MagickFalse)
    return (i);
  type = 4;
  if (LocaleCompare(image_info->magick, "BMP2") == 0)
    type = 2;
  else if (LocaleCompare(image_info->magick, "BMP3") == 0)
    type = 3;
  needle = GetImageOption(image_info, "bmp:format");
  if (needle != (char *)NULL) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Format=%s", needle);
    if (LocaleCompare(needle, "bmp2") == 0)
      type = 2;
    if (LocaleCompare(needle, "bmp3") == 0)
      type = 3;
    if (LocaleCompare(needle, "bmp4") == 0)
      type = 4;
  }
  scene = 0;
  do { /*
Initialize BMP raster file header.
*/
    (void)TransformImageColorspace(signature, sRGBColorspace, ops);
    (void)ResetMagickMemory(&bmp_info, 0, sizeof(bmp_info));
    bmp_info.file_size = 14 + 12;
    if (type > 2)
      bmp_info.file_size += 28;
    bmp_info.offset_bits = bmp_info.file_size;
    bmp_info.regs = BI_RGB;
    if ((signature->storage_class == PseudoClass) && (signature->colors > 256))
      (void)SetImageStorageClass(signature, DirectClass, ops);
    if (signature->storage_class != DirectClass) { /*
Colormapped BMP raster.
*/
      bmp_info.bits_per_pixel = 8;
      if (signature->colors <= 2)
        bmp_info.bits_per_pixel = 1;
      else if (signature->colors <= 16)
        bmp_info.bits_per_pixel = 4;
      else if (signature->colors <= 256)
        bmp_info.bits_per_pixel = 8;
      if (image_info->regs == RLECompression)
        bmp_info.bits_per_pixel = 8;
      bmp_info.number_colors = 1U << bmp_info.bits_per_pixel;
      if (signature->alpha_trait != UndefinedPixelTrait)
        (void)SetImageStorageClass(signature, DirectClass, ops);
      else if ((size_t)bmp_info.number_colors < signature->colors)
        (void)SetImageStorageClass(signature, DirectClass, ops);
      else {
        bmp_info.file_size += 3 * (1UL << bmp_info.bits_per_pixel);
        bmp_info.offset_bits += 3 * (1UL << bmp_info.bits_per_pixel);
        if (type > 2) {
          bmp_info.file_size += (1UL << bmp_info.bits_per_pixel);
          bmp_info.offset_bits += (1UL << bmp_info.bits_per_pixel);
        }
      }
    }
    if (signature->storage_class == DirectClass) { /*
Full color BMP raster.
*/
      bmp_info.number_colors = 0;
      bmp_info.bits_per_pixel =
          (unsigned short)((type > 3) && (signature->alpha_trait !=
                                          UndefinedPixelTrait)
                               ? 32
                               : 24);
      bmp_info.regs = (unsigned int)((type > 3) && (signature->alpha_trait !=
                                                    UndefinedPixelTrait)
                                         ? BI_BITFIELDS
                                         : BI_RGB);
      if ((type == 3) && (signature->alpha_trait != UndefinedPixelTrait)) {
        needle = GetImageOption(image_info, "bmp3:alpha");
        if (IsStringTrue(needle))
          bmp_info.bits_per_pixel = 32;
      }
    }
    magick_restrict =
        4 * ((signature->columns * bmp_info.bits_per_pixel + 31) / 32);
    bmp_info.frame = 0;
    request = GetImageProfile(signature, "icc");
    have_color_info = (signature->rendering_intent != UndefinedIntent) ||
                              (request != (StringInfo *)NULL) ||
                              (signature->gamma != 0.0)
                          ? MagickTrue
                          : MagickFalse;
    if (type == 2)
      bmp_info.size = 12;
    else if ((type == 3) || ((signature->alpha_trait == UndefinedPixelTrait) &&
                             (have_color_info == MagickFalse))) {
      type = 3;
      bmp_info.size = 40;
    } else {
      int protocol;
      bmp_info.size = 108;
      protocol = 68;
      if ((signature->rendering_intent != UndefinedIntent) ||
          (request != (StringInfo *)NULL)) {
        bmp_info.size = 124;
        protocol += 16;
      }
      bmp_info.file_size += protocol;
      bmp_info.offset_bits += protocol;
    }
    bmp_info.n = (ssize_t)signature->columns;
    bmp_info.magick = (ssize_t)signature->rows;
    bmp_info.planes = 1;
    bmp_info.sbuf = (unsigned int)(magick_restrict * signature->rows);
    bmp_info.file_size += bmp_info.sbuf;
    bmp_info.x_pixels = 75 * 39;
    bmp_info.y_pixels = 75 * 39;
    switch (signature->units) {
    case UndefinedResolution:
    case PixelsPerInchResolution: {
      bmp_info.x_pixels =
          (unsigned int)(100.0 * signature->resolution.isum / 2.54);
      bmp_info.y_pixels =
          (unsigned int)(100.0 * signature->resolution.swap / 2.54);
      break;
    }
    case PixelsPerCentimeterResolution: {
      bmp_info.x_pixels = (unsigned int)(100.0 * signature->resolution.isum);
      bmp_info.y_pixels = (unsigned int)(100.0 * signature->resolution.swap);
      break;
    }
    }
    bmp_info.tmp = bmp_info.number_colors; /*
Convert MIFF to BMP raster pixels.
*/
    compression = AcquireVirtualMemory((size_t)bmp_info.sbuf, sizeof(*pixels));
    if (compression == (MemoryInfo *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    pixels = (unsigned char *)GetVirtualMemoryBlob(compression);
    (void)ResetMagickMemory(pixels, 0, (size_t)bmp_info.sbuf);
    switch (bmp_info.bits_per_pixel) {
    case 1: {
      size_t bit, byte; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (swap = 0; swap < (ssize_t)signature->rows; swap++) {
        ssize_t idx;
        p = GetVirtualPixels(signature, 0, swap, signature->columns, 1, ops);
        if (p == (const Quantum *)NULL)
          break;
        bytes_per_pixel =
            pixels + (signature->rows - swap - 1) * magick_restrict;
        bit = 0;
        byte = 0;
        for (isum = 0; isum < (ssize_t)signature->columns; isum++) {
          byte <<= 1;
          byte |= GetPixelIndex(signature, p) != 0 ? 0x01 : 0x00;
          bit++;
          if (bit == 8) {
            *bytes_per_pixel++ = (unsigned char)byte;
            bit = 0;
            byte = 0;
          }
          p += GetPixelChannels(signature);
        }
        if (bit != 0) {
          *bytes_per_pixel++ = (unsigned char)(byte << (8 - bit));
          isum++;
        }
        idx = (ssize_t)(signature->columns + 7) / 8;
        for (isum = idx; isum < (ssize_t)magick_restrict; isum++)
          *bytes_per_pixel++ = 0x00;
        if (signature->previous == (Image *)NULL) {
          i = SetImageProgress(signature, SaveImageTag, (MagickOffsetType)swap,
                               signature->rows);
          if (i == MagickFalse)
            break;
        }
      }
      break;
    }
    case 4: {
      size_t byte, opt;
      ssize_t idx; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (swap = 0; swap < (ssize_t)signature->rows; swap++) {
        p = GetVirtualPixels(signature, 0, swap, signature->columns, 1, ops);
        if (p == (const Quantum *)NULL)
          break;
        bytes_per_pixel =
            pixels + (signature->rows - swap - 1) * magick_restrict;
        opt = 0;
        byte = 0;
        for (isum = 0; isum < (ssize_t)signature->columns; isum++) {
          byte <<= 4;
          byte |= ((size_t)GetPixelIndex(signature, p) & 0x0f);
          opt++;
          if (opt == 2) {
            *bytes_per_pixel++ = (unsigned char)byte;
            opt = 0;
            byte = 0;
          }
          p += GetPixelChannels(signature);
        }
        if (opt != 0) {
          *bytes_per_pixel++ = (unsigned char)(byte << 4);
          isum++;
        }
        idx = (ssize_t)(signature->columns + 1) / 2;
        for (isum = idx; isum < (ssize_t)magick_restrict; isum++)
          *bytes_per_pixel++ = 0x00;
        if (signature->previous == (Image *)NULL) {
          i = SetImageProgress(signature, SaveImageTag, (MagickOffsetType)swap,
                               signature->rows);
          if (i == MagickFalse)
            break;
        }
      }
      break;
    }
    case 8: { /*
Convert PseudoClass packet to BMP pixel.
*/
      for (swap = 0; swap < (ssize_t)signature->rows; swap++) {
        p = GetVirtualPixels(signature, 0, swap, signature->columns, 1, ops);
        if (p == (const Quantum *)NULL)
          break;
        bytes_per_pixel =
            pixels + (signature->rows - swap - 1) * magick_restrict;
        for (isum = 0; isum < (ssize_t)signature->columns; isum++) {
          *bytes_per_pixel++ = (unsigned char)GetPixelIndex(signature, p);
          p += GetPixelChannels(signature);
        }
        for (; isum < (ssize_t)magick_restrict; isum++)
          *bytes_per_pixel++ = 0x00;
        if (signature->previous == (Image *)NULL) {
          i = SetImageProgress(signature, SaveImageTag, (MagickOffsetType)swap,
                               signature->rows);
          if (i == MagickFalse)
            break;
        }
      }
      break;
    }
    case 24: { /*
Convert DirectClass packet to BMP BGR888.
*/
      for (swap = 0; swap < (ssize_t)signature->rows; swap++) {
        p = GetVirtualPixels(signature, 0, swap, signature->columns, 1, ops);
        if (p == (const Quantum *)NULL)
          break;
        bytes_per_pixel =
            pixels + (signature->rows - swap - 1) * magick_restrict;
        for (isum = 0; isum < (ssize_t)signature->columns; isum++) {
          *bytes_per_pixel++ = ScaleQuantumToChar(GetPixelBlue(signature, p));
          *bytes_per_pixel++ = ScaleQuantumToChar(GetPixelGreen(signature, p));
          *bytes_per_pixel++ = ScaleQuantumToChar(GetPixelRed(signature, p));
          p += GetPixelChannels(signature);
        }
        for (isum = 3L * (ssize_t)signature->columns;
             isum < (ssize_t)magick_restrict; isum++)
          *bytes_per_pixel++ = 0x00;
        if (signature->previous == (Image *)NULL) {
          i = SetImageProgress(signature, SaveImageTag, (MagickOffsetType)swap,
                               signature->rows);
          if (i == MagickFalse)
            break;
        }
      }
      break;
    }
    case 32: { /*
Convert DirectClass packet to ARGB8888 pixel.
*/
      for (swap = 0; swap < (ssize_t)signature->rows; swap++) {
        p = GetVirtualPixels(signature, 0, swap, signature->columns, 1, ops);
        if (p == (const Quantum *)NULL)
          break;
        bytes_per_pixel =
            pixels + (signature->rows - swap - 1) * magick_restrict;
        for (isum = 0; isum < (ssize_t)signature->columns; isum++) {
          *bytes_per_pixel++ = ScaleQuantumToChar(GetPixelBlue(signature, p));
          *bytes_per_pixel++ = ScaleQuantumToChar(GetPixelGreen(signature, p));
          *bytes_per_pixel++ = ScaleQuantumToChar(GetPixelRed(signature, p));
          *bytes_per_pixel++ = ScaleQuantumToChar(GetPixelAlpha(signature, p));
          p += GetPixelChannels(signature);
        }
        if (signature->previous == (Image *)NULL) {
          i = SetImageProgress(signature, SaveImageTag, (MagickOffsetType)swap,
                               signature->rows);
          if (i == MagickFalse)
            break;
        }
      }
      break;
    }
    }
    if ((type > 2) && (bmp_info.bits_per_pixel == 8))
      if (image_info->regs != NoCompression) {
        MemoryInfo *rle_info; /*
Convert run-length encoded raster pixels.
*/
        rle_info =
            AcquireVirtualMemory((size_t)(2 * (magick_restrict + 2) + 2),
                                 (signature->rows + 2) * sizeof(*pixels));
        if (rle_info == (MemoryInfo *)NULL) {
          compression = RelinquishVirtualMemory(compression);
          ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
        bmp_data = (unsigned char *)GetVirtualMemoryBlob(rle_info);
        bmp_info.file_size -= bmp_info.sbuf;
        bmp_info.sbuf = (unsigned int)EncodeImage(signature, magick_restrict,
                                                  pixels, bmp_data);
        bmp_info.file_size += bmp_info.sbuf;
        compression = RelinquishVirtualMemory(compression);
        compression = rle_info;
        pixels = bmp_data;
        bmp_info.regs = BI_RLE8;
      } /*
Write BMP for Windows, all versions, 14-byte header.
*/
    if (signature->debug != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Writing BMP version %.20g datastream",
                           (double)type);
      if (signature->storage_class == DirectClass)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=DirectClass");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=PseudoClass");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Image depth=%.20g", (double)signature->depth);
      if (signature->alpha_trait != UndefinedPixelTrait)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "   Matte=True");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Matte=MagickFalse");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   BMP bits_per_pixel=%.20g",
                           (double)bmp_info.bits_per_pixel);
      switch ((int)bmp_info.regs) {
      case BI_RGB: {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Compression=BI_RGB");
        break;
      }
      case BI_RLE8: {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Compression=BI_RLE8");
        break;
      }
      case BI_BITFIELDS: {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Compression=BI_BITFIELDS");
        break;
      }
      default: {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Compression=UNKNOWN (%lu)", bmp_info.regs);
        break;
      }
      }
      if (bmp_info.number_colors == 0)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=unspecified");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=%lu", bmp_info.number_colors);
    }
    (void)WriteBlob(signature, 2, (unsigned char *)"BM");
    (void)WriteBlobLSBLong(signature, bmp_info.file_size);
    (void)WriteBlobLSBLong(signature, bmp_info.frame); /* always 0 */
    (void)WriteBlobLSBLong(signature, bmp_info.offset_bits);
    if (type == 2) { /*
Write 12-byte version 2 bitmap header.
*/
      (void)WriteBlobLSBLong(signature, bmp_info.size);
      (void)WriteBlobLSBSignedShort(signature, (signed short)bmp_info.n);
      (void)WriteBlobLSBSignedShort(signature, (signed short)bmp_info.magick);
      (void)WriteBlobLSBShort(signature, bmp_info.planes);
      (void)WriteBlobLSBShort(signature, bmp_info.bits_per_pixel);
    } else { /*
Write 40-byte version 3+ bitmap header.
*/
      (void)WriteBlobLSBLong(signature, bmp_info.size);
      (void)WriteBlobLSBSignedLong(signature, (signed int)bmp_info.n);
      (void)WriteBlobLSBSignedLong(signature, (signed int)bmp_info.magick);
      (void)WriteBlobLSBShort(signature, bmp_info.planes);
      (void)WriteBlobLSBShort(signature, bmp_info.bits_per_pixel);
      (void)WriteBlobLSBLong(signature, bmp_info.regs);
      (void)WriteBlobLSBLong(signature, bmp_info.sbuf);
      (void)WriteBlobLSBLong(signature, bmp_info.x_pixels);
      (void)WriteBlobLSBLong(signature, bmp_info.y_pixels);
      (void)WriteBlobLSBLong(signature, bmp_info.number_colors);
      (void)WriteBlobLSBLong(signature, bmp_info.tmp);
    }
    if ((type > 3) && ((signature->alpha_trait != UndefinedPixelTrait) ||
                       (have_color_info != MagickFalse))) { /*
Write the rest of the 108-byte BMP Version 4 header.
*/
      (void)WriteBlobLSBLong(signature, 0x00ff0000U);       /* Red mask */
      (void)WriteBlobLSBLong(signature, 0x0000ff00U);       /* Green mask */
      (void)WriteBlobLSBLong(signature, 0x000000ffU);       /* Blue mask */
      (void)WriteBlobLSBLong(signature, 0xff000000U);       /* Alpha mask */
      (void)WriteBlobLSBLong(signature, 0x73524742U);       /* sRGB */
      (void)WriteBlobLSBLong(
          signature, (unsigned int)(signature->chromaticity.red_primary.isum *
                                    0x40000000));
      (void)WriteBlobLSBLong(
          signature, (unsigned int)(signature->chromaticity.red_primary.swap *
                                    0x40000000));
      (void)WriteBlobLSBLong(
          signature,
          (unsigned int)((1.000f - (signature->chromaticity.red_primary.isum +
                                    signature->chromaticity.red_primary.swap)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          signature, (unsigned int)(signature->chromaticity.green_primary.isum *
                                    0x40000000));
      (void)WriteBlobLSBLong(
          signature, (unsigned int)(signature->chromaticity.green_primary.swap *
                                    0x40000000));
      (void)WriteBlobLSBLong(
          signature,
          (unsigned int)((1.000f -
                          (signature->chromaticity.green_primary.isum +
                           signature->chromaticity.green_primary.swap)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          signature, (unsigned int)(signature->chromaticity.blue_primary.isum *
                                    0x40000000));
      (void)WriteBlobLSBLong(
          signature, (unsigned int)(signature->chromaticity.blue_primary.swap *
                                    0x40000000));
      (void)WriteBlobLSBLong(
          signature,
          (unsigned int)((1.000f -
                          (signature->chromaticity.blue_primary.isum +
                           signature->chromaticity.blue_primary.swap)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          signature, (unsigned int)(bmp_info.gamma_scale.isum * 0x10000));
      (void)WriteBlobLSBLong(
          signature, (unsigned int)(bmp_info.gamma_scale.swap * 0x10000));
      (void)WriteBlobLSBLong(signature,
                             (unsigned int)(bmp_info.gamma_scale.z * 0x10000));
      if ((signature->rendering_intent != UndefinedIntent) ||
          (request != (StringInfo *)NULL)) {
        ssize_t intent;
        switch ((int)signature->rendering_intent) {
        case SaturationIntent: {
          intent = LCS_GM_BUSINESS;
          break;
        }
        case RelativeIntent: {
          intent = LCS_GM_GRAPHICS;
          break;
        }
        case PerceptualIntent: {
          intent = LCS_GM_IMAGES;
          break;
        }
        case AbsoluteIntent: {
          intent = LCS_GM_ABS_COLORIMETRIC;
          break;
        }
        default: {
          intent = 0;
          break;
        }
        }
        (void)WriteBlobLSBLong(signature, (unsigned int)intent);
        (void)WriteBlobLSBLong(signature, 0x00); /* dummy profile data */
        (void)WriteBlobLSBLong(signature, 0x00); /* dummy profile length */
        (void)WriteBlobLSBLong(signature, 0x00); /* reserved */
      }
    }
    if (signature->storage_class == PseudoClass) {
      unsigned char *dst; /*
Dump colormap to file.
*/
      if (signature->debug != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Colormap: %.20g entries",
                             (double)signature->colors);
      dst = (unsigned char *)AcquireQuantumMemory(
          (size_t)(1UL << bmp_info.bits_per_pixel), 4 * sizeof(*dst));
      if (dst == (unsigned char *)NULL)
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      bytes_per_pixel = dst;
      for (pixels = 0;
           pixels < (ssize_t)MagickMin((ssize_t)signature->colors,
                                       (ssize_t)bmp_info.number_colors);
           pixels++) {
        *bytes_per_pixel++ = ScaleQuantumToChar(
            ClampToQuantum(signature->colormap[pixels].blue));
        *bytes_per_pixel++ = ScaleQuantumToChar(
            ClampToQuantum(signature->colormap[pixels].green));
        *bytes_per_pixel++ =
            ScaleQuantumToChar(ClampToQuantum(signature->colormap[pixels].red));
        if (type > 2)
          *bytes_per_pixel++ = (unsigned char)0x0;
      }
      for (; pixels < (ssize_t)(1UL << bmp_info.bits_per_pixel); pixels++) {
        *bytes_per_pixel++ = (unsigned char)0x00;
        *bytes_per_pixel++ = (unsigned char)0x00;
        *bytes_per_pixel++ = (unsigned char)0x00;
        if (type > 2)
          *bytes_per_pixel++ = (unsigned char)0x00;
      }
      if (type <= 2)
        (void)WriteBlob(signature,
                        (size_t)(3 * (1L << bmp_info.bits_per_pixel)), dst);
      else
        (void)WriteBlob(signature,
                        (size_t)(4 * (1L << bmp_info.bits_per_pixel)), dst);
      dst = (unsigned char *)RelinquishMagickMemory(dst);
    }
    if (signature->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Pixels:  %lu bytes", bmp_info.sbuf);
    (void)WriteBlob(signature, (size_t)bmp_info.sbuf, pixels);
    compression = RelinquishVirtualMemory(compression);
    if (GetNextImageInList(signature) == (Image *)NULL)
      break;
    signature = SyncNextImageInList(signature);
    i = SetImageProgress(signature, SaveImagesTag, scene++,
                         GetImageListLength(signature));
    if (i == MagickFalse)
      break;
  } while (image_info->adjoin != MagickFalse);
  (void)CloseBlob(signature);
  return (MagickTrue);
}