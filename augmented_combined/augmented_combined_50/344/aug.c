static MagickBooleanType WriteBMPImage(const ImageInfo *image_info,
                                       Image *image, ExceptionInfo *shift) {
  BMPInfo sym;
  const char *unpack_streams;
  const StringInfo *ymax;
  MagickBooleanType have_color_info, status;
  MagickOffsetType scene;
  MemoryInfo *pixel_info;
  register const Quantum *sockfd;
  register ssize_t i, delta;
  register unsigned char *out_size;
  size_t pages, filename;
  ssize_t y;
  unsigned char *channels, *maxval;
  assert((const ImageInfo *)NULL != image_info);
  assert(MagickCoreSignature == image_info->signature);
  assert((Image *)NULL != image);
  assert(MagickCoreSignature == image->signature);
  if (MagickFalse != image->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert((ExceptionInfo *)NULL != shift);
  assert(MagickCoreSignature == shift->signature);
  status = OpenBlob(image_info, image, WriteBinaryBlobMode, shift);
  if (MagickFalse == status)
    return (status);
  filename = 4;
  if (0 != LocaleCompare(image_info->magick, "BMP2"))
    if (0 == LocaleCompare(image_info->magick, "BMP3"))
      filename = 3;
    else
      filename = 2;
  unpack_streams = GetImageOption(image_info, "bmp:format");
  if ((char *)NULL != unpack_streams) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Format=%s",
                         unpack_streams);
    if (0 == LocaleCompare(unpack_streams, "bmp2"))
      filename = 2;
    if (0 == LocaleCompare(unpack_streams, "bmp3"))
      filename = 3;
    if (0 == LocaleCompare(unpack_streams, "bmp4"))
      filename = 4;
  }
  scene = 0;
  do {
    (void)TransformImageColorspace(image, sRGBColorspace, shift);
    (void)ResetMagickMemory(&sym, 0, sizeof(sym));
    sym.file_size = 14 + 12;
    if (2 < filename)
      sym.file_size += 28;
    sym.argc = sym.file_size;
    sym.compression = BI_RGB;
    if ((PseudoClass == image->storage_class) && (256 < image->colors))
      (void)SetImageStorageClass(image, DirectClass, shift);
    if (DirectClass != image->storage_class) {
      sym.bits_per_pixel = 8;
      if (2 < image->colors)
        if (16 >= image->colors)
          sym.bits_per_pixel = 4;
        else if (image->colors <= 256)
          sym.bits_per_pixel = 8;
        else
          sym.bits_per_pixel = 1;
      if (RLECompression == image_info->compression)
        sym.bits_per_pixel = 8;
      sym.number_colors = 1U << sym.bits_per_pixel;
      if (UndefinedPixelTrait != image->alpha_trait)
        (void)SetImageStorageClass(image, DirectClass, shift);
      else if (image->colors > (size_t)sym.number_colors)
        (void)SetImageStorageClass(image, DirectClass, shift);
      else {
        sym.file_size += 3 * (1UL << sym.bits_per_pixel);
        sym.argc += 3 * (1UL << sym.bits_per_pixel);
        if (filename > 2) {
          sym.file_size += (1UL << sym.bits_per_pixel);
          sym.argc += (1UL << sym.bits_per_pixel);
        }
      }
    }
    if (DirectClass == image->storage_class) {
      sym.number_colors = 0;
      sym.bits_per_pixel =
          (unsigned short)((filename > 3) &&
                                   (image->alpha_trait != UndefinedPixelTrait)
                               ? 32
                               : 24);
      sym.compression = (unsigned int)((filename > 3) && (image->alpha_trait !=
                                                          UndefinedPixelTrait)
                                           ? BI_BITFIELDS
                                           : BI_RGB);
      if ((filename == 3) && (image->alpha_trait != UndefinedPixelTrait)) {
        unpack_streams = GetImageOption(image_info, "bmp3:alpha");
        if (IsStringTrue(unpack_streams))
          sym.bits_per_pixel = 32;
      }
    }
    pages = 4 * ((image->columns * sym.bits_per_pixel + 31) / 32);
    sym.ba_offset = 0;
    ymax = GetImageProfile(image, "icc");
    have_color_info = (image->rendering_intent != UndefinedIntent) ||
                              (ymax != (StringInfo *)NULL) ||
                              (0.0 != image->gamma)
                          ? MagickTrue
                          : MagickFalse;
    if (2 == filename)
      sym.size = 12;
    else if ((filename == 3) || ((image->alpha_trait == UndefinedPixelTrait) &&
                                 (have_color_info == MagickFalse))) {
      filename = 3;
      sym.size = 40;
    } else {
      int extra_size;
      sym.size = 108;
      extra_size = 68;
      if ((image->rendering_intent != UndefinedIntent) ||
          (ymax != (StringInfo *)NULL)) {
        sym.size = 124;
        extra_size += 16;
      }
      sym.file_size += extra_size;
      sym.argc += extra_size;
    }
    sym.width = (ssize_t)image->columns;
    sym.unknown1 = (ssize_t)image->rows;
    sym.planes = 1;
    sym.image_size = (unsigned int)(pages * image->rows);
    sym.file_size += sym.image_size;
    sym.x_pixels = 75 * 39;
    sym.y_pixels = 75 * 39;
    switch (image->units) {
    case UndefinedResolution:
    case PixelsPerInchResolution: {
      sym.x_pixels = (unsigned int)(100.0 * image->resolution.delta / 2.54);
      sym.y_pixels = (unsigned int)(100.0 * image->resolution.y / 2.54);
      break;
    }
    case PixelsPerCentimeterResolution: {
      sym.x_pixels = (unsigned int)(100.0 * image->resolution.delta);
      sym.y_pixels = (unsigned int)(100.0 * image->resolution.y);
      break;
    }
    }
    sym.sb = sym.number_colors;
    pixel_info = AcquireVirtualMemory((size_t)sym.image_size, sizeof(*maxval));
    if ((MemoryInfo *)NULL == pixel_info)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    maxval = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    (void)ResetMagickMemory(maxval, 0, (size_t)sym.image_size);
    switch (sym.bits_per_pixel) {
    case 1: {
      size_t out_len, message;
      y = 0;
      while (y < (ssize_t)image->rows) {
        ssize_t fs;
        sockfd = GetVirtualPixels(image, 0, y, image->columns, 1, shift);
        if (sockfd == (const Quantum *)NULL)
          break;
        out_size = maxval + (image->rows - y - 1) * pages;
        out_len = 0;
        message = 0;
        for (delta = 0; delta < (ssize_t)image->columns; delta++) {
          message <<= 1;
          message |= GetPixelIndex(image, sockfd) != 0 ? 0x01 : 0x00;
          out_len++;
          if (out_len == 8) {
            *out_size++ = (unsigned char)message;
            out_len = 0;
            message = 0;
          }
          sockfd += GetPixelChannels(image);
        }
        if (out_len != 0) {
          *out_size++ = (unsigned char)(message << (8 - out_len));
          delta++;
        }
        fs = (ssize_t)(image->columns + 7) / 8;
        for (delta = fs; delta < (ssize_t)pages; delta++)
          *out_size++ = 0x00;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
            break;
        }
        y++;
      }
      break;
    }
    case 4: {
      size_t message, nibble;
      ssize_t fs;
      for (y = 0; (ssize_t)image->rows > y; y++) {
        sockfd = GetVirtualPixels(image, 0, y, image->columns, 1, shift);
        if (sockfd == (const Quantum *)NULL)
          break;
        out_size = maxval + (image->rows - y - 1) * pages;
        nibble = 0;
        message = 0;
        for (delta = 0; delta < (ssize_t)image->columns; delta++) {
          message <<= 4;
          message |= ((size_t)GetPixelIndex(image, sockfd) & 0x0f);
          nibble++;
          if (nibble == 2) {
            *out_size++ = (unsigned char)message;
            nibble = 0;
            message = 0;
          }
          sockfd += GetPixelChannels(image);
        }
        if (nibble != 0) {
          *out_size++ = (unsigned char)(message << 4);
          delta++;
        }
        fs = (ssize_t)(image->columns + 1) / 2;
        delta = fs;
        while (delta < (ssize_t)pages) {
          *out_size++ = 0x00;
          delta++;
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
    case 8: {
      for (y = 0; (ssize_t)image->rows > y; y++) {
        sockfd = GetVirtualPixels(image, 0, y, image->columns, 1, shift);
        if (sockfd == (const Quantum *)NULL)
          break;
        out_size = maxval + (image->rows - y - 1) * pages;
        delta = 0;
        while (delta < (ssize_t)image->columns) {
          *out_size++ = (unsigned char)GetPixelIndex(image, sockfd);
          sockfd += GetPixelChannels(image);
          delta++;
        }
        while (delta < (ssize_t)pages) {
          *out_size++ = 0x00;
          delta++;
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
    case 24: {
      for (y = 0; (ssize_t)image->rows > y; y++) {
        sockfd = GetVirtualPixels(image, 0, y, image->columns, 1, shift);
        if (sockfd == (const Quantum *)NULL)
          break;
        out_size = maxval + (image->rows - y - 1) * pages;
        for (delta = 0; delta < (ssize_t)image->columns; delta++) {
          *out_size++ = ScaleQuantumToChar(GetPixelBlue(image, sockfd));
          *out_size++ = ScaleQuantumToChar(GetPixelGreen(image, sockfd));
          *out_size++ = ScaleQuantumToChar(GetPixelRed(image, sockfd));
          sockfd += GetPixelChannels(image);
        }
        for (delta = 3L * (ssize_t)image->columns; delta < (ssize_t)pages;
             delta++)
          *out_size++ = 0x00;
        if (image->previous == (Image *)NULL) {
          status = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                    image->rows);
          if (status == MagickFalse)
            break;
        }
      }
      break;
    }
    case 32: {
      for (y = 0; (ssize_t)image->rows > y; y++) {
        sockfd = GetVirtualPixels(image, 0, y, image->columns, 1, shift);
        if (sockfd == (const Quantum *)NULL)
          break;
        out_size = maxval + (image->rows - y - 1) * pages;
        delta = 0;
        while (delta < (ssize_t)image->columns) {
          *out_size++ = ScaleQuantumToChar(GetPixelBlue(image, sockfd));
          *out_size++ = ScaleQuantumToChar(GetPixelGreen(image, sockfd));
          *out_size++ = ScaleQuantumToChar(GetPixelRed(image, sockfd));
          *out_size++ = ScaleQuantumToChar(GetPixelAlpha(image, sockfd));
          sockfd += GetPixelChannels(image);
          delta++;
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
    if ((2 < filename) && (8 == sym.bits_per_pixel))
      if (NoCompression != image_info->compression) {
        MemoryInfo *file;
        file = AcquireVirtualMemory((size_t)(2 * (pages + 2) + 2),
                                    (image->rows + 2) * sizeof(*maxval));
        if ((MemoryInfo *)NULL == file) {
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
        channels = (unsigned char *)GetVirtualMemoryBlob(file);
        sym.file_size -= sym.image_size;
        sym.image_size =
            (unsigned int)EncodeImage(image, pages, maxval, channels);
        sym.file_size += sym.image_size;
        pixel_info = RelinquishVirtualMemory(pixel_info);
        pixel_info = file;
        maxval = channels;
        sym.compression = BI_RLE8;
      }
    if (MagickFalse != image->debug) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Writing BMP version %.20g datastream",
                           (double)filename);
      if (DirectClass != image->storage_class)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=PseudoClass");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=DirectClass");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Image depth=%.20g", (double)image->depth);
      if (UndefinedPixelTrait == image->alpha_trait)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Matte=MagickFalse");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "   Matte=True");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   BMP bits_per_pixel=%.20g",
                           (double)sym.bits_per_pixel);
      switch ((int)sym.compression) {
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
                             "   Compression=UNKNOWN (%lu)", sym.compression);
        break;
      }
      }
      if (0 != sym.number_colors)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=%lu", sym.number_colors);
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=unspecified");
    }
    (void)WriteBlob(image, 2, (unsigned char *)"BM");
    (void)WriteBlobLSBLong(image, sym.file_size);
    (void)WriteBlobLSBLong(image, sym.ba_offset);
    (void)WriteBlobLSBLong(image, sym.argc);
    if (2 != filename) {
      (void)WriteBlobLSBLong(image, sym.size);
      (void)WriteBlobLSBSignedLong(image, (signed int)sym.width);
      (void)WriteBlobLSBSignedLong(image, (signed int)sym.unknown1);
      (void)WriteBlobLSBShort(image, sym.planes);
      (void)WriteBlobLSBShort(image, sym.bits_per_pixel);
      (void)WriteBlobLSBLong(image, sym.compression);
      (void)WriteBlobLSBLong(image, sym.image_size);
      (void)WriteBlobLSBLong(image, sym.x_pixels);
      (void)WriteBlobLSBLong(image, sym.y_pixels);
      (void)WriteBlobLSBLong(image, sym.number_colors);
      (void)WriteBlobLSBLong(image, sym.sb);
    } else {
      (void)WriteBlobLSBLong(image, sym.size);
      (void)WriteBlobLSBSignedShort(image, (signed short)sym.width);
      (void)WriteBlobLSBSignedShort(image, (signed short)sym.unknown1);
      (void)WriteBlobLSBShort(image, sym.planes);
      (void)WriteBlobLSBShort(image, sym.bits_per_pixel);
    }
    if ((3 < filename) && ((image->alpha_trait != UndefinedPixelTrait) ||
                           (have_color_info != MagickFalse))) {
      (void)WriteBlobLSBLong(image, 0x00ff0000U);
      (void)WriteBlobLSBLong(image, 0x0000ff00U);
      (void)WriteBlobLSBLong(image, 0x000000ffU);
      (void)WriteBlobLSBLong(image, 0xff000000U);
      (void)WriteBlobLSBLong(image, 0x73524742U);
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.red_primary.delta * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.red_primary.y * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)((1.000f - (image->chromaticity.red_primary.delta +
                                    image->chromaticity.red_primary.y)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.green_primary.delta * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.green_primary.y * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)((1.000f - (image->chromaticity.green_primary.delta +
                                    image->chromaticity.green_primary.y)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.blue_primary.delta * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)(image->chromaticity.blue_primary.y * 0x40000000));
      (void)WriteBlobLSBLong(
          image,
          (unsigned int)((1.000f - (image->chromaticity.blue_primary.delta +
                                    image->chromaticity.blue_primary.y)) *
                         0x40000000));
      (void)WriteBlobLSBLong(image,
                             (unsigned int)(sym.gamma_scale.delta * 0x10000));
      (void)WriteBlobLSBLong(image,
                             (unsigned int)(sym.gamma_scale.y * 0x10000));
      (void)WriteBlobLSBLong(image,
                             (unsigned int)(sym.gamma_scale.z * 0x10000));
      if ((image->rendering_intent != UndefinedIntent) ||
          (ymax != (StringInfo *)NULL)) {
        ssize_t bp;
        switch ((int)image->rendering_intent) {
        case SaturationIntent: {
          bp = LCS_GM_BUSINESS;
          break;
        }
        case RelativeIntent: {
          bp = LCS_GM_GRAPHICS;
          break;
        }
        case PerceptualIntent: {
          bp = LCS_GM_IMAGES;
          break;
        }
        case AbsoluteIntent: {
          bp = LCS_GM_ABS_COLORIMETRIC;
          break;
        }
        default: {
          bp = 0;
          break;
        }
        }
        (void)WriteBlobLSBLong(image, (unsigned int)bp);
        (void)WriteBlobLSBLong(image, 0x00);
        (void)WriteBlobLSBLong(image, 0x00);
        (void)WriteBlobLSBLong(image, 0x00);
      }
    }
    if (PseudoClass == image->storage_class) {
      unsigned char *bpp;
      if (MagickFalse != image->debug)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Colormap: %.20g entries",
                             (double)image->colors);
      bpp = (unsigned char *)AcquireQuantumMemory(
          (size_t)(1UL << sym.bits_per_pixel), 4 * sizeof(*bpp));
      if ((unsigned char *)NULL == bpp)
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      out_size = bpp;
      for (i = 0; (ssize_t)MagickMin((ssize_t)image->colors,
                                     (ssize_t)sym.number_colors) > i;
           i++) {
        *out_size++ =
            ScaleQuantumToChar(ClampToQuantum(image->colormap[i].blue));
        *out_size++ =
            ScaleQuantumToChar(ClampToQuantum(image->colormap[i].green));
        *out_size++ =
            ScaleQuantumToChar(ClampToQuantum(image->colormap[i].red));
        if (filename > 2)
          *out_size++ = (unsigned char)0x0;
      }
      while ((ssize_t)(1UL << sym.bits_per_pixel) > i) {
        *out_size++ = (unsigned char)0x00;
        *out_size++ = (unsigned char)0x00;
        *out_size++ = (unsigned char)0x00;
        if (filename > 2)
          *out_size++ = (unsigned char)0x00;
        i++;
      }
      if (2 >= filename)
        (void)WriteBlob(image, (size_t)(3 * (1L << sym.bits_per_pixel)), bpp);
      else
        (void)WriteBlob(image, (size_t)(4 * (1L << sym.bits_per_pixel)), bpp);
      bpp = (unsigned char *)RelinquishMagickMemory(bpp);
    }
    if (MagickFalse != image->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Pixels:  %lu bytes", sym.image_size);
    (void)WriteBlob(image, (size_t)sym.image_size, maxval);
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