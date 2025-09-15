static MagickBooleanType WriteBMPImage(const ImageInfo *mode, Image *image,
                                       ExceptionInfo *next) {
  BMPInfo bmp_info;
  const char *option;
  const StringInfo *number_pixels;
  MagickBooleanType have_color_info, status;
  MagickOffsetType sv;
  MemoryInfo *pixel_info;
  register const Quantum *p;
  register ssize_t images, x;
  register unsigned char *q;
  size_t sample_size, rowbytes;
  ssize_t y;
  unsigned char *bmp_data, *channels; /*
Open output image file.
*/
  assert(mode != (const ImageInfo *)NULL);
  assert(mode->signature == MagickCoreSignature);
  assert(image != (Image *)NULL);
  assert(image->signature == MagickCoreSignature);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert(next != (ExceptionInfo *)NULL);
  assert(next->signature == MagickCoreSignature);
  status = OpenBlob(mode, image, WriteBinaryBlobMode, next);
  if (status == MagickFalse)
    return (status);
  rowbytes = 4;
  if (LocaleCompare(mode->magick, "BMP2") == 0)
    rowbytes = 2;
  else if (LocaleCompare(mode->magick, "BMP3") == 0)
    rowbytes = 3;
  option = GetImageOption(mode, "bmp:format");
  if (option != (char *)NULL) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Format=%s", option);
    if (LocaleCompare(option, "bmp2") == 0)
      rowbytes = 2;
    if (LocaleCompare(option, "bmp3") == 0)
      rowbytes = 3;
    if (LocaleCompare(option, "bmp4") == 0)
      rowbytes = 4;
  }
  sv = 0;
  do { /*
Initialize BMP raster file header.
*/
    (void)TransformImageColorspace(image, sRGBColorspace, next);
    (void)ResetMagickMemory(&bmp_info, 0, sizeof(bmp_info));
    bmp_info.col = 14 + 12;
    if (rowbytes > 2)
      bmp_info.col += 28;
    bmp_info.prev = bmp_info.col;
    bmp_info.gamma = BI_RGB;
    if ((image->storage_class == PseudoClass) && (image->colors > 256))
      (void)SetImageStorageClass(image, DirectClass, next);
    if (image->storage_class != DirectClass) { /*
Colormapped BMP raster.
*/
      bmp_info.bits_per_pixel = 8;
      if (image->colors <= 2)
        bmp_info.bits_per_pixel = 1;
      else if (image->colors <= 16)
        bmp_info.bits_per_pixel = 4;
      else if (image->colors <= 256)
        bmp_info.bits_per_pixel = 8;
      if (mode->gamma == RLECompression)
        bmp_info.bits_per_pixel = 8;
      bmp_info.stats = 1U << bmp_info.bits_per_pixel;
      if (image->alpha_trait != UndefinedPixelTrait)
        (void)SetImageStorageClass(image, DirectClass, next);
      else if ((size_t)bmp_info.stats < image->colors)
        (void)SetImageStorageClass(image, DirectClass, next);
      else {
        bmp_info.col += 3 * (1UL << bmp_info.bits_per_pixel);
        bmp_info.prev += 3 * (1UL << bmp_info.bits_per_pixel);
        if (rowbytes > 2) {
          bmp_info.col += (1UL << bmp_info.bits_per_pixel);
          bmp_info.prev += (1UL << bmp_info.bits_per_pixel);
        }
      }
    }
    if (image->storage_class == DirectClass) { /*
Full color BMP raster.
*/
      bmp_info.stats = 0;
      bmp_info.bits_per_pixel =
          (unsigned short)((rowbytes > 3) &&
                                   (image->alpha_trait != UndefinedPixelTrait)
                               ? 32
                               : 24);
      bmp_info.gamma = (unsigned int)((rowbytes > 3) && (image->alpha_trait !=
                                                         UndefinedPixelTrait)
                                          ? BI_BITFIELDS
                                          : BI_RGB);
      if ((rowbytes == 3) && (image->alpha_trait != UndefinedPixelTrait)) {
        option = GetImageOption(mode, "bmp3:alpha");
        if (IsStringTrue(option))
          bmp_info.bits_per_pixel = 32;
      }
    }
    sample_size = 4 * ((image->columns * bmp_info.bits_per_pixel + 31) / 32);
    bmp_info.tag_value = 0;
    number_pixels = GetImageProfile(image, "icc");
    have_color_info = (image->rendering_intent != UndefinedIntent) ||
                              (number_pixels != (StringInfo *)NULL) ||
                              (image->gamma != 0.0)
                          ? MagickTrue
                          : MagickFalse;
    if (rowbytes == 2)
      bmp_info.size = 12;
    else if ((rowbytes == 3) || ((image->alpha_trait == UndefinedPixelTrait) &&
                                 (have_color_info == MagickFalse))) {
      rowbytes = 3;
      bmp_info.size = 40;
    } else {
      int extra_size;
      bmp_info.size = 108;
      extra_size = 68;
      if ((image->rendering_intent != UndefinedIntent) ||
          (number_pixels != (StringInfo *)NULL)) {
        bmp_info.size = 124;
        extra_size += 16;
      }
      bmp_info.col += extra_size;
      bmp_info.prev += extra_size;
    }
    if ((image->columns != (signed int)image->columns) ||
        (image->rows != (signed int)image->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    bmp_info.nbytes = (ssize_t)image->columns;
    bmp_info.height = (ssize_t)image->rows;
    bmp_info.number_colors = 1;
    bmp_info.pb = (unsigned long)(sample_size * image->rows);
    bmp_info.col += bmp_info.pb;
    bmp_info.x_pixels = 75 * 39;
    bmp_info.swap = 75 * 39;
    switch (image->units) {
    case UndefinedResolution:
    case PixelsPerInchResolution: {
      bmp_info.x_pixels = (unsigned int)(100.0 * image->resolution.x / 2.54);
      bmp_info.swap = (unsigned int)(100.0 * image->resolution.y / 2.54);
      break;
    }
    case PixelsPerCentimeterResolution: {
      bmp_info.x_pixels = (unsigned int)(100.0 * image->resolution.x);
      bmp_info.swap = (unsigned int)(100.0 * image->resolution.y);
      break;
    }
    }
    bmp_info.user_data = bmp_info.stats; /*
Convert MIFF to BMP raster pixels.
*/
    pixel_info = AcquireVirtualMemory((size_t)bmp_info.pb, sizeof(*channels));
    if (pixel_info == (MemoryInfo *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    channels = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    (void)ResetMagickMemory(channels, 0, (size_t)bmp_info.pb);
    switch (bmp_info.bits_per_pixel) {
    case 1: {
      size_t success, byte; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (y = 0; y < (ssize_t)image->rows; y++) {
        ssize_t offset;
        p = GetVirtualPixels(image, 0, y, image->columns, 1, next);
        if (p == (const Quantum *)NULL)
          break;
        q = channels + (image->rows - y - 1) * sample_size;
        success = 0;
        byte = 0;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          byte <<= 1;
          byte |= GetPixelIndex(image, p) != 0 ? 0x01 : 0x00;
          success++;
          if (success == 8) {
            *q++ = (unsigned char)byte;
            success = 0;
            byte = 0;
          }
          p += GetPixelChannels(image);
        }
        if (success != 0) {
          *q++ = (unsigned char)(byte << (8 - success));
          x++;
        }
        offset = (ssize_t)(image->columns + 7) / 8;
        for (x = offset; x < (ssize_t)sample_size; x++)
          *q++ = 0x00;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
            break;
        }
      }
      break;
    }
    case 4: {
      size_t byte, name_len;
      ssize_t offset; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (y = 0; y < (ssize_t)image->rows; y++) {
        p = GetVirtualPixels(image, 0, y, image->columns, 1, next);
        if (p == (const Quantum *)NULL)
          break;
        q = channels + (image->rows - y - 1) * sample_size;
        name_len = 0;
        byte = 0;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          byte <<= 4;
          byte |= ((size_t)GetPixelIndex(image, p) & 0x0f);
          name_len++;
          if (name_len == 2) {
            *q++ = (unsigned char)byte;
            name_len = 0;
            byte = 0;
          }
          p += GetPixelChannels(image);
        }
        if (name_len != 0) {
          *q++ = (unsigned char)(byte << 4);
          x++;
        }
        offset = (ssize_t)(image->columns + 1) / 2;
        for (x = offset; x < (ssize_t)sample_size; x++)
          *q++ = 0x00;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
            break;
        }
      }
      break;
    }
    case 8: { /*
Convert PseudoClass packet to BMP pixel.
*/
      for (y = 0; y < (ssize_t)image->rows; y++) {
        p = GetVirtualPixels(image, 0, y, image->columns, 1, next);
        if (p == (const Quantum *)NULL)
          break;
        q = channels + (image->rows - y - 1) * sample_size;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          *q++ = (unsigned char)GetPixelIndex(image, p);
          p += GetPixelChannels(image);
        }
        for (; x < (ssize_t)sample_size; x++)
          *q++ = 0x00;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
            break;
        }
      }
      break;
    }
    case 24: { /*
Convert DirectClass packet to BMP BGR888.
*/
      for (y = 0; y < (ssize_t)image->rows; y++) {
        p = GetVirtualPixels(image, 0, y, image->columns, 1, next);
        if (p == (const Quantum *)NULL)
          break;
        q = channels + (image->rows - y - 1) * sample_size;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          *q++ = ScaleQuantumToChar(GetPixelBlue(image, p));
          *q++ = ScaleQuantumToChar(GetPixelGreen(image, p));
          *q++ = ScaleQuantumToChar(GetPixelRed(image, p));
          p += GetPixelChannels(image);
        }
        for (x = 3L * (ssize_t)image->columns; x < (ssize_t)sample_size; x++)
          *q++ = 0x00;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
            break;
        }
      }
      break;
    }
    case 32: { /*
Convert DirectClass packet to ARGB8888 pixel.
*/
      for (y = 0; y < (ssize_t)image->rows; y++) {
        p = GetVirtualPixels(image, 0, y, image->columns, 1, next);
        if (p == (const Quantum *)NULL)
          break;
        q = channels + (image->rows - y - 1) * sample_size;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          *q++ = ScaleQuantumToChar(GetPixelBlue(image, p));
          *q++ = ScaleQuantumToChar(GetPixelGreen(image, p));
          *q++ = ScaleQuantumToChar(GetPixelRed(image, p));
          *q++ = ScaleQuantumToChar(GetPixelAlpha(image, p));
          p += GetPixelChannels(image);
        }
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
    if ((rowbytes > 2) && (bmp_info.bits_per_pixel == 8))
      if (mode->gamma != NoCompression) {
        MemoryInfo *np; /*
Convert run-length encoded raster pixels.
*/
        np = AcquireVirtualMemory((size_t)(2 * (sample_size + 2) + 2),
                                  (image->rows + 2) * sizeof(*channels));
        if (np == (MemoryInfo *)NULL) {
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
        bmp_data = (unsigned char *)GetVirtualMemoryBlob(np);
        bmp_info.col -= bmp_info.pb;
        bmp_info.pb =
            (unsigned int)EncodeImage(image, sample_size, channels, bmp_data);
        bmp_info.col += bmp_info.pb;
        pixel_info = RelinquishVirtualMemory(pixel_info);
        pixel_info = np;
        channels = bmp_data;
        bmp_info.gamma = BI_RLE8;
      } /*
Write BMP for Windows, all versions, 14-byte header.
*/
    if (image->debug != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Writing BMP version %.20g datastream",
                           (double)rowbytes);
      if (image->storage_class == DirectClass)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=DirectClass");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=PseudoClass");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Image depth=%.20g", (double)image->depth);
      if (image->alpha_trait != UndefinedPixelTrait)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "   Matte=True");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Matte=MagickFalse");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   BMP bits_per_pixel=%.20g",
                           (double)bmp_info.bits_per_pixel);
      switch ((int)bmp_info.gamma) {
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
                             "   Compression=UNKNOWN (%lu)", bmp_info.gamma);
        break;
      }
      }
      if (bmp_info.stats == 0)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=unspecified");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=%lu", bmp_info.stats);
    }
    (void)WriteBlob(image, 2, (unsigned char *)"BM");
    (void)WriteBlobLSBLong(image, bmp_info.col);
    (void)WriteBlobLSBLong(image, bmp_info.tag_value); /* always 0 */
    (void)WriteBlobLSBLong(image, bmp_info.prev);
    if (rowbytes == 2) { /*
Write 12-byte version 2 bitmap header.
*/
      (void)WriteBlobLSBLong(image, bmp_info.size);
      (void)WriteBlobLSBSignedShort(image, (signed short)bmp_info.nbytes);
      (void)WriteBlobLSBSignedShort(image, (signed short)bmp_info.height);
      (void)WriteBlobLSBShort(image, bmp_info.number_colors);
      (void)WriteBlobLSBShort(image, bmp_info.bits_per_pixel);
    } else { /*
Write 40-byte version 3+ bitmap header.
*/
      (void)WriteBlobLSBLong(image, bmp_info.size);
      (void)WriteBlobLSBSignedLong(image, (signed int)bmp_info.nbytes);
      (void)WriteBlobLSBSignedLong(image, (signed int)bmp_info.height);
      (void)WriteBlobLSBShort(image, bmp_info.number_colors);
      (void)WriteBlobLSBShort(image, bmp_info.bits_per_pixel);
      (void)WriteBlobLSBLong(image, bmp_info.gamma);
      (void)WriteBlobLSBLong(image, bmp_info.pb);
      (void)WriteBlobLSBLong(image, bmp_info.x_pixels);
      (void)WriteBlobLSBLong(image, bmp_info.swap);
      (void)WriteBlobLSBLong(image, bmp_info.stats);
      (void)WriteBlobLSBLong(image, bmp_info.user_data);
    }
    if ((rowbytes > 3) && ((image->alpha_trait != UndefinedPixelTrait) ||
                           (have_color_info != MagickFalse))) { /*
Write the rest of the 108-byte BMP Version 4 header.
*/
      (void)WriteBlobLSBLong(image, 0x00ff0000U);               /* Red mask */
      (void)WriteBlobLSBLong(image, 0x0000ff00U);               /* Green mask */
      (void)WriteBlobLSBLong(image, 0x000000ffU);               /* Blue mask */
      (void)WriteBlobLSBLong(image, 0xff000000U);               /* Alpha mask */
      (void)WriteBlobLSBLong(image, 0x73524742U);               /* sRGB */
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.red_primary.x * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.red_primary.y * 0x40000000));
      (void)WriteBlobLSBLong(
          image, (unsigned int)((1.000f - (image->chromaticity.red_primary.x +
                                           image->chromaticity.red_primary.y)) *
                                0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.green_primary.x * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.green_primary.y * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)((1.000f - (image->chromaticity.green_primary.x +
                                    image->chromaticity.green_primary.y)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.blue_primary.x * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.blue_primary.y * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)((1.000f - (image->chromaticity.blue_primary.x +
                                    image->chromaticity.blue_primary.y)) *
                         0x40000000));
      (void)WriteBlobLSBLong(image,
                             (unsigned int)(bmp_info.gamma_scale.x * 0x10000));
      (void)WriteBlobLSBLong(image,
                             (unsigned int)(bmp_info.gamma_scale.y * 0x10000));
      (void)WriteBlobLSBLong(image,
                             (unsigned int)(bmp_info.gamma_scale.z * 0x10000));
      if ((image->rendering_intent != UndefinedIntent) ||
          (number_pixels != (StringInfo *)NULL)) {
        ssize_t intent;
        switch ((int)image->rendering_intent) {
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
        (void)WriteBlobLSBLong(image, (unsigned int)intent);
        (void)WriteBlobLSBLong(image, 0x00); /* dummy profile data */
        (void)WriteBlobLSBLong(image, 0x00); /* dummy profile length */
        (void)WriteBlobLSBLong(image, 0x00); /* reserved */
      }
    }
    if (image->storage_class == PseudoClass) {
      unsigned char *bmp_colormap; /*
Dump colormap to file.
*/
      if (image->debug != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Colormap: %.20g entries",
                             (double)image->colors);
      bmp_colormap = (unsigned char *)AcquireQuantumMemory(
          (size_t)(1UL << bmp_info.bits_per_pixel), 4 * sizeof(*bmp_colormap));
      if (bmp_colormap == (unsigned char *)NULL)
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      q = bmp_colormap;
      for (images = 0; images < (ssize_t)MagickMin((ssize_t)image->colors,
                                                   (ssize_t)bmp_info.stats);
           images++) {
        *q++ = ScaleQuantumToChar(ClampToQuantum(image->colormap[images].blue));
        *q++ =
            ScaleQuantumToChar(ClampToQuantum(image->colormap[images].green));
        *q++ = ScaleQuantumToChar(ClampToQuantum(image->colormap[images].red));
        if (rowbytes > 2)
          *q++ = (unsigned char)0x0;
      }
      for (; images < (ssize_t)(1UL << bmp_info.bits_per_pixel); images++) {
        *q++ = (unsigned char)0x00;
        *q++ = (unsigned char)0x00;
        *q++ = (unsigned char)0x00;
        if (rowbytes > 2)
          *q++ = (unsigned char)0x00;
      }
      if (rowbytes <= 2)
        (void)WriteBlob(image, (size_t)(3 * (1L << bmp_info.bits_per_pixel)),
                        bmp_colormap);
      else
        (void)WriteBlob(image, (size_t)(4 * (1L << bmp_info.bits_per_pixel)),
                        bmp_colormap);
      bmp_colormap = (unsigned char *)RelinquishMagickMemory(bmp_colormap);
    }
    if (image->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Pixels:  %lu bytes", bmp_info.pb);
    (void)WriteBlob(image, (size_t)bmp_info.pb, channels);
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if (GetNextImageInList(image) == (Image *)NULL)
      break;
    image = SyncNextImageInList(image);
    status =
        SetImageProgress(image, SaveImagesTag, sv++, GetImageListLength(image));
    if (status == MagickFalse)
      break;
  } while (mode->adjoin != MagickFalse);
  (void)CloseBlob(image);
  return (MagickTrue);
}