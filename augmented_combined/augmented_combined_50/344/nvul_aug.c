static MagickBooleanType WriteBMPImage(const ImageInfo *parent, Image *image,
                                       ExceptionInfo *bit) {
  BMPInfo tv_usec;
  const char *insn;
  const StringInfo *f;
  MagickBooleanType have_color_info, owner;
  MagickOffsetType ts;
  MemoryInfo *pixel_info;
  register const Quantum *plane;
  register ssize_t i, x;
  register unsigned char *q;
  size_t bytes_per_line, pool;
  ssize_t y;
  unsigned char *bmp_data, *pixels;
  assert((const ImageInfo *)NULL != parent);
  assert(MagickCoreSignature == parent->signature);
  assert((Image *)NULL != image);
  assert(MagickCoreSignature == image->signature);
  if (MagickFalse != image->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert((ExceptionInfo *)NULL != bit);
  assert(MagickCoreSignature == bit->signature);
  owner = OpenBlob(parent, image, WriteBinaryBlobMode, bit);
  if (MagickFalse == owner)
    return (owner);
  pool = 4;
  if (0 != LocaleCompare(parent->magick, "BMP2"))
    if (0 == LocaleCompare(parent->magick, "BMP3"))
      pool = 3;
    else
      pool = 2;
  insn = GetImageOption(parent, "bmp:format");
  if ((char *)NULL != insn) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Format=%s", insn);
    if (0 == LocaleCompare(insn, "bmp2"))
      pool = 2;
    if (0 == LocaleCompare(insn, "bmp3"))
      pool = 3;
    if (0 == LocaleCompare(insn, "bmp4"))
      pool = 4;
  }
  ts = 0;
  do {
    (void)TransformImageColorspace(image, sRGBColorspace, bit);
    (void)ResetMagickMemory(&tv_usec, 0, sizeof(tv_usec));
    tv_usec.pixel = 14 + 12;
    if (2 < pool)
      tv_usec.pixel += 28;
    tv_usec.offset_bits = tv_usec.pixel;
    tv_usec.msg = BI_RGB;
    if ((PseudoClass == image->storage_class) && (256 < image->colors))
      (void)SetImageStorageClass(image, DirectClass, bit);
    if (DirectClass != image->storage_class) {
      tv_usec.field = 8;
      if (2 < image->colors)
        if (16 >= image->colors)
          tv_usec.field = 4;
        else if (image->colors <= 256)
          tv_usec.field = 8;
        else
          tv_usec.field = 1;
      if (RLECompression == parent->msg)
        tv_usec.field = 8;
      tv_usec.number_colors = 1U << tv_usec.field;
      if (UndefinedPixelTrait != image->alpha_trait)
        (void)SetImageStorageClass(image, DirectClass, bit);
      else if (image->colors > (size_t)tv_usec.number_colors)
        (void)SetImageStorageClass(image, DirectClass, bit);
      else {
        tv_usec.pixel += 3 * (1UL << tv_usec.field);
        tv_usec.offset_bits += 3 * (1UL << tv_usec.field);
        if (pool > 2) {
          tv_usec.pixel += (1UL << tv_usec.field);
          tv_usec.offset_bits += (1UL << tv_usec.field);
        }
      }
    }
    if (DirectClass == image->storage_class) {
      tv_usec.number_colors = 0;
      tv_usec.field = (unsigned short)((pool > 3) && (image->alpha_trait !=
                                                      UndefinedPixelTrait)
                                           ? 32
                                           : 24);
      tv_usec.msg = (unsigned int)((pool > 3) && (image->alpha_trait !=
                                                  UndefinedPixelTrait)
                                       ? BI_BITFIELDS
                                       : BI_RGB);
      if ((3 == pool) && (image->alpha_trait != UndefinedPixelTrait)) {
        insn = GetImageOption(parent, "bmp3:alpha");
        if (IsStringTrue(insn))
          tv_usec.field = 32;
      }
    }
    bytes_per_line = 4 * ((image->columns * tv_usec.field + 31) / 32);
    tv_usec.y = 0;
    f = GetImageProfile(image, "icc");
    have_color_info = (image->rendering_intent != UndefinedIntent) ||
                              (f != (StringInfo *)NULL) || (0.0 != image->gamma)
                          ? MagickTrue
                          : MagickFalse;
    if (2 == pool)
      tv_usec.nb_sections = 12;
    else if ((pool == 3) || ((image->alpha_trait == UndefinedPixelTrait) &&
                             (have_color_info == MagickFalse))) {
      pool = 3;
      tv_usec.nb_sections = 40;
    } else {
      int compression;
      tv_usec.nb_sections = 108;
      compression = 68;
      if ((image->rendering_intent != UndefinedIntent) ||
          (f != (StringInfo *)NULL)) {
        tv_usec.nb_sections = 124;
        compression += 16;
      }
      tv_usec.pixel += compression;
      tv_usec.offset_bits += compression;
    }
    if (((signed int)image->columns != image->columns) ||
        ((signed int)image->rows != image->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    tv_usec.width = (ssize_t)image->columns;
    tv_usec.height = (ssize_t)image->rows;
    tv_usec.planes = 1;
    tv_usec.image_size = (unsigned long)(bytes_per_line * image->rows);
    tv_usec.pixel += tv_usec.image_size;
    tv_usec.x_pixels = 75 * 39;
    tv_usec.signature = 75 * 39;
    switch (image->units) {
    case UndefinedResolution:
    case PixelsPerInchResolution: {
      tv_usec.x_pixels = (unsigned int)(100.0 * image->resolution.x / 2.54);
      tv_usec.signature = (unsigned int)(100.0 * image->resolution.y / 2.54);
      break;
    }
    case PixelsPerCentimeterResolution: {
      tv_usec.x_pixels = (unsigned int)(100.0 * image->resolution.x);
      tv_usec.signature = (unsigned int)(100.0 * image->resolution.y);
      break;
    }
    }
    tv_usec.list = tv_usec.number_colors;
    pixel_info =
        AcquireVirtualMemory((size_t)tv_usec.image_size, sizeof(*pixels));
    if ((MemoryInfo *)NULL == pixel_info)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    pixels = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
    (void)ResetMagickMemory(pixels, 0, (size_t)tv_usec.image_size);
    switch (tv_usec.field) {
    case 1: {
      size_t bit, sample_size;
      for (y = 0; (ssize_t)image->rows > y; y++) {
        ssize_t pin;
        plane = GetVirtualPixels(image, 0, y, image->columns, 1, bit);
        if (plane == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
        bit = 0;
        sample_size = 0;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          sample_size <<= 1;
          sample_size |= GetPixelIndex(image, plane) != 0 ? 0x01 : 0x00;
          bit++;
          if (bit == 8) {
            *q++ = (unsigned char)sample_size;
            bit = 0;
            sample_size = 0;
          }
          plane += GetPixelChannels(image);
        }
        if (bit != 0) {
          *q++ = (unsigned char)(sample_size << (8 - bit));
          x++;
        }
        pin = (ssize_t)(image->columns + 7) / 8;
        x = pin;
        while (x < (ssize_t)bytes_per_line) {
          *q++ = 0x00;
          x++;
        }
        if (image->previous == (Image *)NULL) {
          owner = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                   image->rows);
          if (owner == MagickFalse)
            break;
        }
      }
      break;
    }
    case 4: {
      size_t sample_size, nibble;
      ssize_t pin;
      y = 0;
      while (y < (ssize_t)image->rows) {
        plane = GetVirtualPixels(image, 0, y, image->columns, 1, bit);
        if (plane == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
        nibble = 0;
        sample_size = 0;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          sample_size <<= 4;
          sample_size |= ((size_t)GetPixelIndex(image, plane) & 0x0f);
          nibble++;
          if (nibble == 2) {
            *q++ = (unsigned char)sample_size;
            nibble = 0;
            sample_size = 0;
          }
          plane += GetPixelChannels(image);
        }
        if (nibble != 0) {
          *q++ = (unsigned char)(sample_size << 4);
          x++;
        }
        pin = (ssize_t)(image->columns + 1) / 2;
        for (x = pin; x < (ssize_t)bytes_per_line; x++)
          *q++ = 0x00;
        if (image->previous == (Image *)NULL) {
          owner = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                   image->rows);
          if (owner == MagickFalse)
            break;
        }
        y++;
      }
      break;
    }
    case 8: {
      y = 0;
      while (y < (ssize_t)image->rows) {
        plane = GetVirtualPixels(image, 0, y, image->columns, 1, bit);
        if (plane == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          *q++ = (unsigned char)GetPixelIndex(image, plane);
          plane += GetPixelChannels(image);
        }
        for (; x < (ssize_t)bytes_per_line; x++)
          *q++ = 0x00;
        if (image->previous == (Image *)NULL) {
          owner = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                   image->rows);
          if (owner == MagickFalse)
            break;
        }
        y++;
      }
      break;
    }
    case 24: {
      for (y = 0; (ssize_t)image->rows > y; y++) {
        plane = GetVirtualPixels(image, 0, y, image->columns, 1, bit);
        if (plane == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          *q++ = ScaleQuantumToChar(GetPixelBlue(image, plane));
          *q++ = ScaleQuantumToChar(GetPixelGreen(image, plane));
          *q++ = ScaleQuantumToChar(GetPixelRed(image, plane));
          plane += GetPixelChannels(image);
        }
        x = 3L * (ssize_t)image->columns;
        while (x < (ssize_t)bytes_per_line) {
          *q++ = 0x00;
          x++;
        }
        if (image->previous == (Image *)NULL) {
          owner = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                   image->rows);
          if (owner == MagickFalse)
            break;
        }
      }
      break;
    }
    case 32: {
      y = 0;
      while (y < (ssize_t)image->rows) {
        plane = GetVirtualPixels(image, 0, y, image->columns, 1, bit);
        if (plane == (const Quantum *)NULL)
          break;
        q = pixels + (image->rows - y - 1) * bytes_per_line;
        for (x = 0; x < (ssize_t)image->columns; x++) {
          *q++ = ScaleQuantumToChar(GetPixelBlue(image, plane));
          *q++ = ScaleQuantumToChar(GetPixelGreen(image, plane));
          *q++ = ScaleQuantumToChar(GetPixelRed(image, plane));
          *q++ = ScaleQuantumToChar(GetPixelAlpha(image, plane));
          plane += GetPixelChannels(image);
        }
        if (image->previous == (Image *)NULL) {
          owner = SetImageProgress(image, SaveImageTag, (MagickOffsetType)y,
                                   image->rows);
          if (owner == MagickFalse)
            break;
        }
        y++;
      }
      break;
    }
    }
    if ((2 < pool) && (8 == tv_usec.field))
      if (NoCompression != parent->msg) {
        MemoryInfo *hdr;
        hdr = AcquireVirtualMemory((size_t)(2 * (bytes_per_line + 2) + 2),
                                   (image->rows + 2) * sizeof(*pixels));
        if ((MemoryInfo *)NULL == hdr) {
          pixel_info = RelinquishVirtualMemory(pixel_info);
          ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
        bmp_data = (unsigned char *)GetVirtualMemoryBlob(hdr);
        tv_usec.pixel -= tv_usec.image_size;
        tv_usec.image_size =
            (unsigned int)EncodeImage(image, bytes_per_line, pixels, bmp_data);
        tv_usec.pixel += tv_usec.image_size;
        pixel_info = RelinquishVirtualMemory(pixel_info);
        pixel_info = hdr;
        pixels = bmp_data;
        tv_usec.msg = BI_RLE8;
      }
    if (MagickFalse != image->debug) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Writing BMP version %.20g datastream",
                           (double)pool);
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
                           (double)tv_usec.field);
      switch ((int)tv_usec.msg) {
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
                             "   Compression=UNKNOWN (%lu)", tv_usec.msg);
        break;
      }
      }
      if (0 != tv_usec.number_colors)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=%lu", tv_usec.number_colors);
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=unspecified");
    }
    (void)WriteBlob(image, 2, (unsigned char *)"BM");
    (void)WriteBlobLSBLong(image, tv_usec.pixel);
    (void)WriteBlobLSBLong(image, tv_usec.y);
    (void)WriteBlobLSBLong(image, tv_usec.offset_bits);
    if (2 != pool) {
      (void)WriteBlobLSBLong(image, tv_usec.nb_sections);
      (void)WriteBlobLSBSignedLong(image, (signed int)tv_usec.width);
      (void)WriteBlobLSBSignedLong(image, (signed int)tv_usec.height);
      (void)WriteBlobLSBShort(image, tv_usec.planes);
      (void)WriteBlobLSBShort(image, tv_usec.field);
      (void)WriteBlobLSBLong(image, tv_usec.msg);
      (void)WriteBlobLSBLong(image, tv_usec.image_size);
      (void)WriteBlobLSBLong(image, tv_usec.x_pixels);
      (void)WriteBlobLSBLong(image, tv_usec.signature);
      (void)WriteBlobLSBLong(image, tv_usec.number_colors);
      (void)WriteBlobLSBLong(image, tv_usec.list);
    } else {
      (void)WriteBlobLSBLong(image, tv_usec.nb_sections);
      (void)WriteBlobLSBSignedShort(image, (signed short)tv_usec.width);
      (void)WriteBlobLSBSignedShort(image, (signed short)tv_usec.height);
      (void)WriteBlobLSBShort(image, tv_usec.planes);
      (void)WriteBlobLSBShort(image, tv_usec.field);
    }
    if ((3 < pool) && ((image->alpha_trait != UndefinedPixelTrait) ||
                       (have_color_info != MagickFalse))) {
      (void)WriteBlobLSBLong(image, 0x00ff0000U);
      (void)WriteBlobLSBLong(image, 0x0000ff00U);
      (void)WriteBlobLSBLong(image, 0x000000ffU);
      (void)WriteBlobLSBLong(image, 0xff000000U);
      (void)WriteBlobLSBLong(image, 0x73524742U);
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
                             (unsigned int)(tv_usec.gamma_scale.x * 0x10000));
      (void)WriteBlobLSBLong(image,
                             (unsigned int)(tv_usec.gamma_scale.y * 0x10000));
      (void)WriteBlobLSBLong(image,
                             (unsigned int)(tv_usec.gamma_scale.z * 0x10000));
      if ((image->rendering_intent != UndefinedIntent) ||
          (f != (StringInfo *)NULL)) {
        ssize_t id;
        switch ((int)image->rendering_intent) {
        case SaturationIntent: {
          id = LCS_GM_BUSINESS;
          break;
        }
        case RelativeIntent: {
          id = LCS_GM_GRAPHICS;
          break;
        }
        case PerceptualIntent: {
          id = LCS_GM_IMAGES;
          break;
        }
        case AbsoluteIntent: {
          id = LCS_GM_ABS_COLORIMETRIC;
          break;
        }
        default: {
          id = 0;
          break;
        }
        }
        (void)WriteBlobLSBLong(image, (unsigned int)id);
        (void)WriteBlobLSBLong(image, 0x00);
        (void)WriteBlobLSBLong(image, 0x00);
        (void)WriteBlobLSBLong(image, 0x00);
      }
    }
    if (PseudoClass == image->storage_class) {
      unsigned char *bmp_colormap;
      if (MagickFalse != image->debug)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Colormap: %.20g entries",
                             (double)image->colors);
      bmp_colormap = (unsigned char *)AcquireQuantumMemory(
          (size_t)(1UL << tv_usec.field), 4 * sizeof(*bmp_colormap));
      if ((unsigned char *)NULL == bmp_colormap)
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      q = bmp_colormap;
      for (i = 0; (ssize_t)MagickMin((ssize_t)image->colors,
                                     (ssize_t)tv_usec.number_colors) > i;
           i++) {
        *q++ = ScaleQuantumToChar(ClampToQuantum(image->colormap[i].blue));
        *q++ = ScaleQuantumToChar(ClampToQuantum(image->colormap[i].green));
        *q++ = ScaleQuantumToChar(ClampToQuantum(image->colormap[i].red));
        if (pool > 2)
          *q++ = (unsigned char)0x0;
      }
      while ((ssize_t)(1UL << tv_usec.field) > i) {
        *q++ = (unsigned char)0x00;
        *q++ = (unsigned char)0x00;
        *q++ = (unsigned char)0x00;
        if (pool > 2)
          *q++ = (unsigned char)0x00;
        i++;
      }
      if (2 >= pool)
        (void)WriteBlob(image, (size_t)(3 * (1L << tv_usec.field)),
                        bmp_colormap);
      else
        (void)WriteBlob(image, (size_t)(4 * (1L << tv_usec.field)),
                        bmp_colormap);
      bmp_colormap = (unsigned char *)RelinquishMagickMemory(bmp_colormap);
    }
    if (MagickFalse != image->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Pixels:  %lu bytes", tv_usec.image_size);
    (void)WriteBlob(image, (size_t)tv_usec.image_size, pixels);
    pixel_info = RelinquishVirtualMemory(pixel_info);
    if ((Image *)NULL == GetNextImageInList(image))
      break;
    image = SyncNextImageInList(image);
    owner =
        SetImageProgress(image, SaveImagesTag, ts++, GetImageListLength(image));
    if (MagickFalse == owner)
      break;
  } while (MagickFalse != parent->adjoin);
  (void)CloseBlob(image);
  return (MagickTrue);
}