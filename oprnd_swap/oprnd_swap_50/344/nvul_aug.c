static MagickBooleanType WriteBMPImage(const ImageInfo *image_info,
                                       Image *image, ExceptionInfo *exception) {
  BMPInfo bmp_info;
  const char *option;
  const StringInfo *profile;
  MagickBooleanType have_color_info, status;
  MagickOffsetType scene;
  MemoryInfo *pixel_info;
  register const Quantum *p;
  register ssize_t i, x;
  register unsigned char *q;
  size_t bytes_per_line, type;
  ssize_t y;
  unsigned char *bmp_data, *pixels; /*
Open output image file.
*/
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  assert((Image *)NULL != image);
  assert(MagickCoreSignature == image->signature);
  if (MagickFalse != image->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  status = OpenBlob(image_info, image, WriteBinaryBlobMode, exception);
  if (MagickFalse == status)
    return (status);
  type = 4;
  if (0 == LocaleCompare(image_info->magick, "BMP2"))
    type = 2;
  else if (0 == LocaleCompare(image_info->magick, "BMP3"))
    type = 3;
  option = GetImageOption(image_info, "bmp:format");
  if ((char *)NULL != option) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Format=%s", option);
    if (0 == LocaleCompare(option, "bmp2"))
      type = 2;
    if (0 == LocaleCompare(option, "bmp3"))
      type = 3;
    if (0 == LocaleCompare(option, "bmp4"))
      type = 4;
  }
  scene = 0;
  do { /*
Initialize BMP raster file header.
*/
    (void)TransformImageColorspace(image, sRGBColorspace, exception);
    (void)ResetMagickMemory(&bmp_info, 0, sizeof(bmp_info));
    bmp_info.file_size = 14 + 12;
    if (2 < type)
      bmp_info.file_size += 28;
    bmp_info.offset_bits = bmp_info.file_size;
    bmp_info.compression = BI_RGB;
    if ((PseudoClass == image->storage_class) && (256 < image->colors))
      (void)SetImageStorageClass(image, DirectClass, exception);
    if (DirectClass != image->storage_class) { /*
Colormapped BMP raster.
*/
      bmp_info.bits_per_pixel = 8;
      if (2 >= image->colors)
        bmp_info.bits_per_pixel = 1;
      else if (image->colors <= 16)
        bmp_info.bits_per_pixel = 4;
      else if (image->colors <= 256)
        bmp_info.bits_per_pixel = 8;
      if (RLECompression == image_info->compression)
        bmp_info.bits_per_pixel = 8;
      bmp_info.number_colors = 1U << bmp_info.bits_per_pixel;
      if (UndefinedPixelTrait != image->alpha_trait)
        (void)SetImageStorageClass(image, DirectClass, exception);
      else if ((size_t)bmp_info.number_colors < image->colors)
        (void)SetImageStorageClass(image, DirectClass, exception);
      else {
        bmp_info.file_size += 3 * (1UL << bmp_info.bits_per_pixel);
        bmp_info.offset_bits += 3 * (1UL << bmp_info.bits_per_pixel);
        if (type > 2) {
          bmp_info.file_size += (1UL << bmp_info.bits_per_pixel);
          bmp_info.offset_bits += (1UL << bmp_info.bits_per_pixel);
        }
      }
    }
    if (DirectClass == image->storage_class) { /*
Full color BMP raster.
*/
      bmp_info.number_colors = 0;
      bmp_info.bits_per_pixel =
          (unsigned short)((type > 3) &&
                                   (image->alpha_trait != UndefinedPixelTrait)
                               ? 32
                               : 24);
      bmp_info.compression = (unsigned int)((type > 3) && (image->alpha_trait !=
                                                           UndefinedPixelTrait)
                                                ? BI_BITFIELDS
                                                : BI_RGB);
      if ((type == 3) && (image->alpha_trait != UndefinedPixelTrait)) {
        option = GetImageOption(image_info, "bmp3:alpha");
        if (IsStringTrue(option))
          bmp_info.bits_per_pixel = 32;
      }
    }
    bytes_per_line = 4 * ((image->columns * bmp_info.bits_per_pixel + 31) / 32);
    bmp_info.ba_offset = 0;
    profile = GetImageProfile(image, "icc");
    have_color_info = (image->rendering_intent != UndefinedIntent) ||
                              (profile != (StringInfo *)NULL) ||
                              (0.0 != image->gamma)
                          ? MagickTrue
                          : MagickFalse;
    if (2 == type)
      bmp_info.size = 12;
    else if ((type == 3) || ((image->alpha_trait == UndefinedPixelTrait) &&
                             (have_color_info == MagickFalse))) {
      type = 3;
      bmp_info.size = 40;
    } else {
      int extra_size;
      bmp_info.size = 108;
      extra_size = 68;
      if ((image->rendering_intent != UndefinedIntent) ||
          (profile != (StringInfo *)NULL)) {
        bmp_info.size = 124;
        extra_size += 16;
      }
      bmp_info.file_size += extra_size;
      bmp_info.offset_bits += extra_size;
    }
    if (((signed int)image->columns != image->columns) ||
        ((signed int)image->rows != image->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    bmp_info.width = (ssize_t)image->columns;
    bmp_info.height = (ssize_t)image->rows;
    bmp_info.planes = 1;
    bmp_info.image_size = (unsigned long)(bytes_per_line * image->rows);
    bmp_info.file_size += bmp_info.image_size;
    bmp_info.x_pixels = 75 * 39;
    bmp_info.y_pixels = 75 * 39;
    switch (image->units) {
    case UndefinedResolution:
    case PixelsPerInchResolution: {
      bmp_info.x_pixels = (unsigned int)(100.0 * image->resolution.x / 2.54);
      bmp_info.y_pixels = (unsigned int)(100.0 * image->resolution.y / 2.54);
      break;
    }
    case PixelsPerCentimeterResolution: {
      bmp_info.x_pixels = (unsigned int)(100.0 * image->resolution.x);
      bmp_info.y_pixels = (unsigned int)(100.0 * image->resolution.y);
      break;
    }
    }
    bmp_info.colors_important = bmp_info.number_colors; /*
Convert MIFF to BMP raster pixels.
*/
    pixel_info =
        AcquireVirtualMemory((size_t)bmp_info.image_size, sizeof(*pixels));
    if ((MemoryInfo *)NULL == pixel_info)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    pixels = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    (void)ResetMagickMemory(pixels, 0, (size_t)bmp_info.image_size);
    switch (bmp_info.bits_per_pixel) {
    case 1: {
      size_t bit, byte; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (y = 0; (ssize_t)image->rows > y; y++) {
        ssize_t offset;
        p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);
        if (p == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
        bit = 0;
        byte = 0;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          byte <<= 1;
          byte |= GetPixelIndex(image, p) != 0 ? 0x01 : 0x00;
          bit++;
          if (bit == 8) {
            *q++ = (unsigned char)byte;
            bit = 0;
            byte = 0;
          }
          p += GetPixelChannels(image);
        }
        if (bit != 0) {
          *q++ = (unsigned char)(byte << (8 - bit));
          x++;
        }
        offset = (ssize_t)(image->columns + 7) / 8;
        for (x = offset; x < (ssize_t)bytes_per_line; x++)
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
      size_t byte, nibble;
      ssize_t offset; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (y = 0; (ssize_t)image->rows > y; y++) {
        p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);
        if (p == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
        nibble = 0;
        byte = 0;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          byte <<= 4;
          byte |= ((size_t)GetPixelIndex(image, p) & 0x0f);
          nibble++;
          if (nibble == 2) {
            *q++ = (unsigned char)byte;
            nibble = 0;
            byte = 0;
          }
          p += GetPixelChannels(image);
        }
        if (nibble != 0) {
          *q++ = (unsigned char)(byte << 4);
          x++;
        }
        offset = (ssize_t)(image->columns + 1) / 2;
        for (x = offset; x < (ssize_t)bytes_per_line; x++)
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
      for (y = 0; (ssize_t)image->rows > y; y++) {
        p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);
        if (p == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          *q++ = (unsigned char)GetPixelIndex(image, p);
          p += GetPixelChannels(image);
        }
        for (; x < (ssize_t)bytes_per_line; x++)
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
      for (y = 0; (ssize_t)image->rows > y; y++) {
        p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);
        if (p == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          *q++ = ScaleQuantumToChar(GetPixelBlue(image, p));
          *q++ = ScaleQuantumToChar(GetPixelGreen(image, p));
          *q++ = ScaleQuantumToChar(GetPixelRed(image, p));
          p += GetPixelChannels(image);
        }
        for (x = 3L * (ssize_t)image->columns; x < (ssize_t)bytes_per_line; x++)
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
      for (y = 0; (ssize_t)image->rows > y; y++) {
        p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);
        if (p == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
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
    if ((2 < type) && (8 == bmp_info.bits_per_pixel))
      if (NoCompression != image_info->compression) {
        MemoryInfo *rle_info; /*
Convert run-length encoded raster pixels.
*/
        rle_info = AcquireVirtualMemory((size_t)(2 * (bytes_per_line + 2) + 2),
                                        (image->rows + 2) * sizeof(*pixels));
        if ((MemoryInfo *)NULL == rle_info) {
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
        bmp_data = (unsigned char *)GetVirtualMemoryBlob(rle_info);
        bmp_info.file_size -= bmp_info.image_size;
        bmp_info.image_size =
            (unsigned int)EncodeImage(image, bytes_per_line, pixels, bmp_data);
        bmp_info.file_size += bmp_info.image_size;
        pixel_info = RelinquishVirtualMemory(pixel_info);
        pixel_info = rle_info;
        pixels = bmp_data;
        bmp_info.compression = BI_RLE8;
      } /*
Write BMP for Windows, all versions, 14-byte header.
*/
    if (MagickFalse != image->debug) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Writing BMP version %.20g datastream",
                           (double)type);
      if (DirectClass == image->storage_class)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=DirectClass");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=PseudoClass");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Image depth=%.20g", (double)image->depth);
      if (UndefinedPixelTrait != image->alpha_trait)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "   Matte=True");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Matte=MagickFalse");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   BMP bits_per_pixel=%.20g",
                           (double)bmp_info.bits_per_pixel);
      switch ((int)bmp_info.compression) {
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
                             "   Compression=UNKNOWN (%lu)",
                             bmp_info.compression);
        break;
      }
      }
      if (0 == bmp_info.number_colors)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=unspecified");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=%lu", bmp_info.number_colors);
    }
    (void)WriteBlob(image, 2, (unsigned char *)"BM");
    (void)WriteBlobLSBLong(image, bmp_info.file_size);
    (void)WriteBlobLSBLong(image, bmp_info.ba_offset); /* always 0 */
    (void)WriteBlobLSBLong(image, bmp_info.offset_bits);
    if (2 == type) { /*
Write 12-byte version 2 bitmap header.
*/
      (void)WriteBlobLSBLong(image, bmp_info.size);
      (void)WriteBlobLSBSignedShort(image, (signed short)bmp_info.width);
      (void)WriteBlobLSBSignedShort(image, (signed short)bmp_info.height);
      (void)WriteBlobLSBShort(image, bmp_info.planes);
      (void)WriteBlobLSBShort(image, bmp_info.bits_per_pixel);
    } else { /*
Write 40-byte version 3+ bitmap header.
*/
      (void)WriteBlobLSBLong(image, bmp_info.size);
      (void)WriteBlobLSBSignedLong(image, (signed int)bmp_info.width);
      (void)WriteBlobLSBSignedLong(image, (signed int)bmp_info.height);
      (void)WriteBlobLSBShort(image, bmp_info.planes);
      (void)WriteBlobLSBShort(image, bmp_info.bits_per_pixel);
      (void)WriteBlobLSBLong(image, bmp_info.compression);
      (void)WriteBlobLSBLong(image, bmp_info.image_size);
      (void)WriteBlobLSBLong(image, bmp_info.x_pixels);
      (void)WriteBlobLSBLong(image, bmp_info.y_pixels);
      (void)WriteBlobLSBLong(image, bmp_info.number_colors);
      (void)WriteBlobLSBLong(image, bmp_info.colors_important);
    }
    if ((3 < type) && ((image->alpha_trait != UndefinedPixelTrait) ||
                       (have_color_info != MagickFalse))) { /*
Write the rest of the 108-byte BMP Version 4 header.
*/
      (void)WriteBlobLSBLong(image, 0x00ff0000U);           /* Red mask */
      (void)WriteBlobLSBLong(image, 0x0000ff00U);           /* Green mask */
      (void)WriteBlobLSBLong(image, 0x000000ffU);           /* Blue mask */
      (void)WriteBlobLSBLong(image, 0xff000000U);           /* Alpha mask */
      (void)WriteBlobLSBLong(image, 0x73524742U);           /* sRGB */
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
          (profile != (StringInfo *)NULL)) {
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
    if (PseudoClass == image->storage_class) {
      unsigned char *bmp_colormap; /*
Dump colormap to file.
*/
      if (MagickFalse != image->debug)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Colormap: %.20g entries",
                             (double)image->colors);
      bmp_colormap = (unsigned char *)AcquireQuantumMemory(
          (size_t)(1UL << bmp_info.bits_per_pixel), 4 * sizeof(*bmp_colormap));
      if ((unsigned char *)NULL == bmp_colormap)
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      q = bmp_colormap;
      for (i = 0; (ssize_t)MagickMin((ssize_t)image->colors,
                                     (ssize_t)bmp_info.number_colors) > i;
           i++) {
        *q++ = ScaleQuantumToChar(ClampToQuantum(image->colormap[i].blue));
        *q++ = ScaleQuantumToChar(ClampToQuantum(image->colormap[i].green));
        *q++ = ScaleQuantumToChar(ClampToQuantum(image->colormap[i].red));
        if (type > 2)
          *q++ = (unsigned char)0x0;
      }
      for (; (ssize_t)(1UL << bmp_info.bits_per_pixel) > i; i++) {
        *q++ = (unsigned char)0x00;
        *q++ = (unsigned char)0x00;
        *q++ = (unsigned char)0x00;
        if (type > 2)
          *q++ = (unsigned char)0x00;
      }
      if (2 >= type)
        (void)WriteBlob(image, (size_t)(3 * (1L << bmp_info.bits_per_pixel)),
                        bmp_colormap);
      else
        (void)WriteBlob(image, (size_t)(4 * (1L << bmp_info.bits_per_pixel)),
                        bmp_colormap);
      bmp_colormap = (unsigned char *)RelinquishMagickMemory(bmp_colormap);
    }
    if (MagickFalse != image->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Pixels:  %lu bytes", bmp_info.image_size);
    (void)WriteBlob(image, (size_t)bmp_info.image_size, pixels);
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if ((Image *)NULL == GetNextImageInList(image))
      break;
    image = SyncNextImageInList(image);
    status = SetImageProgress(image, SaveImagesTag, scene++,
                              GetImageListLength(image));
    if (MagickFalse == status)
      break;
  } while (MagickFalse != image_info->adjoin);
  (void)CloseBlob(image);
  return (MagickTrue);
}