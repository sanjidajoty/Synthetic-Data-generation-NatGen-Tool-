static MagickBooleanType WriteBMPImage(const ImageInfo *file_size, Image *entry,
                                       ExceptionInfo *plane) {
  BMPInfo t2;
  const char *z;
  const StringInfo *types_size;
  MagickBooleanType rv, start;
  MagickOffsetType argv;
  MemoryInfo *bpp;
  register const Quantum *sequence;
  register ssize_t packet_size, err;
  register unsigned char *metadata;
  size_t pi, format;
  ssize_t class_name;
  unsigned char *g, *diff;
  assert((const ImageInfo *)NULL != file_size);
  assert(MagickCoreSignature == file_size->signature);
  assert((Image *)NULL != entry);
  assert(MagickCoreSignature == entry->signature);
  if (MagickFalse != entry->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", entry->filename);
  assert((ExceptionInfo *)NULL != plane);
  assert(MagickCoreSignature == plane->signature);
  start = OpenBlob(file_size, entry, WriteBinaryBlobMode, plane);
  if (MagickFalse == start)
    return (start);
  format = 4;
  if (0 != LocaleCompare(file_size->magick, "BMP2"))
    if (0 == LocaleCompare(file_size->magick, "BMP3"))
      format = 3;
    else
      format = 2;
  z = GetImageOption(file_size, "bmp:format");
  if ((char *)NULL != z) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Format=%s", z);
    if (0 == LocaleCompare(z, "bmp2"))
      format = 2;
    if (0 == LocaleCompare(z, "bmp3"))
      format = 3;
    if (0 == LocaleCompare(z, "bmp4"))
      format = 4;
  }
  argv = 0;
  do {
    (void)TransformImageColorspace(entry, sRGBColorspace, plane);
    (void)ResetMagickMemory(&t2, 0, sizeof(t2));
    t2.dir = 14 + 12;
    if (2 < format)
      t2.dir += 28;
    t2.property = t2.dir;
    t2.status = BI_RGB;
    if ((PseudoClass == entry->storage_class) && (256 < entry->colors))
      (void)SetImageStorageClass(entry, DirectClass, plane);
    if (DirectClass != entry->storage_class) {
      t2.pages = 8;
      if (2 < entry->colors)
        if (16 >= entry->colors)
          t2.pages = 4;
        else if (256 >= entry->colors)
          t2.pages = 8;
        else
          t2.pages = 1;
      if (RLECompression == file_size->status)
        t2.pages = 8;
      t2.channel = 1U << t2.pages;
      if (UndefinedPixelTrait != entry->alpha_trait)
        (void)SetImageStorageClass(entry, DirectClass, plane);
      else if (entry->colors <= (size_t)t2.channel) {
        t2.dir += 3 * (1UL << t2.pages);
        t2.property += 3 * (1UL << t2.pages);
        if (2 < format) {
          t2.dir += (1UL << t2.pages);
          t2.property += (1UL << t2.pages);
        }
      } else
        (void)SetImageStorageClass(entry, DirectClass, plane);
    }
    if (DirectClass == entry->storage_class) {
      t2.channel = 0;
      t2.pages = (unsigned short)((3 < format) && (UndefinedPixelTrait !=
                                                   entry->alpha_trait)
                                      ? 32
                                      : 24);
      t2.status = (unsigned int)((3 < format) && (UndefinedPixelTrait !=
                                                  entry->alpha_trait)
                                     ? BI_BITFIELDS
                                     : BI_RGB);
      if ((3 == format) && (UndefinedPixelTrait != entry->alpha_trait)) {
        z = GetImageOption(file_size, "bmp3:alpha");
        if (IsStringTrue(z))
          t2.pages = 32;
      }
    }
    pi = 4 * ((entry->columns * t2.pages + 31) / 32);
    t2.bytes_per_pixel = 0;
    types_size = GetImageProfile(entry, "icc");
    rv = (UndefinedIntent != entry->rendering_intent) ||
                 ((StringInfo *)NULL != types_size) || (0.0 != entry->gamma)
             ? MagickTrue
             : MagickFalse;
    if (2 == format)
      t2.indexes = 12;
    else if ((3 == format) || ((UndefinedPixelTrait == entry->alpha_trait) &&
                               (MagickFalse == rv))) {
      format = 3;
      t2.indexes = 40;
    } else {
      int avail_in;
      t2.indexes = 108;
      avail_in = 68;
      if ((UndefinedIntent != entry->rendering_intent) ||
          ((StringInfo *)NULL != types_size)) {
        t2.indexes = 124;
        avail_in += 16;
      }
      t2.dir += avail_in;
      t2.property += avail_in;
    }
    if (((signed int)entry->columns != entry->columns) ||
        ((signed int)entry->rows != entry->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    t2.buff = (ssize_t)entry->columns;
    t2.unknown3 = (ssize_t)entry->rows;
    t2.code = 1;
    t2.second = (unsigned long)(pi * entry->rows);
    t2.dir += t2.second;
    t2.s_len = 75 * 39;
    t2.owner = 75 * 39;
    switch (entry->units) {
    case UndefinedResolution:
    case PixelsPerInchResolution: {
      t2.s_len = (unsigned int)(100.0 * entry->resolution.err / 2.54);
      t2.owner = (unsigned int)(100.0 * entry->resolution.class_name / 2.54);
      break;
    }
    case PixelsPerCentimeterResolution: {
      t2.s_len = (unsigned int)(100.0 * entry->resolution.err);
      t2.owner = (unsigned int)(100.0 * entry->resolution.class_name);
      break;
    }
    }
    t2.iov = t2.channel;
    bpp = AcquireVirtualMemory((size_t)t2.second, sizeof(*diff));
    if ((MemoryInfo *)NULL == bpp)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    diff = (unsigned char *)GetVirtualMemoryBlob(bpp);
    (void)ResetMagickMemory(diff, 0, (size_t)t2.second);
    switch (t2.pages) {
    case 1: {
      size_t rm, m;
      for (class_name = 0; (ssize_t)entry->rows > class_name; class_name++) {
        ssize_t mrb;
        sequence =
            GetVirtualPixels(entry, 0, class_name, entry->columns, 1, plane);
        if ((const Quantum *)NULL == sequence)
          break;
        metadata = diff + (entry->rows - class_name - 1) * pi;
        rm = 0;
        m = 0;
        for (err = 0; (ssize_t)entry->columns > err; err++) {
          m <<= 1;
          m |= 0 != GetPixelIndex(entry, sequence) ? 0x01 : 0x00;
          rm++;
          if (8 == rm) {
            *metadata++ = (unsigned char)m;
            rm = 0;
            m = 0;
          }
          sequence += GetPixelChannels(entry);
        }
        if (0 != rm) {
          *metadata++ = (unsigned char)(m << (8 - rm));
          err++;
        }
        mrb = (ssize_t)(entry->columns + 7) / 8;
        err = mrb;
        while ((ssize_t)pi > err) {
          *metadata++ = 0x00;
          err++;
        }
        if ((Image *)NULL == entry->previous) {
          start = SetImageProgress(entry, SaveImageTag,
                                   (MagickOffsetType)class_name, entry->rows);
          if (MagickFalse == start)
            break;
        }
      }
      break;
    }
    case 4: {
      size_t m, packets;
      ssize_t mrb;
      class_name = 0;
      while ((ssize_t)entry->rows > class_name) {
        sequence =
            GetVirtualPixels(entry, 0, class_name, entry->columns, 1, plane);
        if ((const Quantum *)NULL == sequence)
          break;
        metadata = diff + (entry->rows - class_name - 1) * pi;
        packets = 0;
        m = 0;
        for (err = 0; (ssize_t)entry->columns > err; err++) {
          m <<= 4;
          m |= ((size_t)GetPixelIndex(entry, sequence) & 0x0f);
          packets++;
          if (2 == packets) {
            *metadata++ = (unsigned char)m;
            packets = 0;
            m = 0;
          }
          sequence += GetPixelChannels(entry);
        }
        if (0 != packets) {
          *metadata++ = (unsigned char)(m << 4);
          err++;
        }
        mrb = (ssize_t)(entry->columns + 1) / 2;
        for (err = mrb; (ssize_t)pi > err; err++)
          *metadata++ = 0x00;
        if ((Image *)NULL == entry->previous) {
          start = SetImageProgress(entry, SaveImageTag,
                                   (MagickOffsetType)class_name, entry->rows);
          if (MagickFalse == start)
            break;
        }
        class_name++;
      }
      break;
    }
    case 8: {
      class_name = 0;
      while ((ssize_t)entry->rows > class_name) {
        sequence =
            GetVirtualPixels(entry, 0, class_name, entry->columns, 1, plane);
        if ((const Quantum *)NULL == sequence)
          break;
        metadata = diff + (entry->rows - class_name - 1) * pi;
        for (err = 0; (ssize_t)entry->columns > err; err++) {
          *metadata++ = (unsigned char)GetPixelIndex(entry, sequence);
          sequence += GetPixelChannels(entry);
        }
        for (; (ssize_t)pi > err; err++)
          *metadata++ = 0x00;
        if ((Image *)NULL == entry->previous) {
          start = SetImageProgress(entry, SaveImageTag,
                                   (MagickOffsetType)class_name, entry->rows);
          if (MagickFalse == start)
            break;
        }
        class_name++;
      }
      break;
    }
    case 24: {
      for (class_name = 0; (ssize_t)entry->rows > class_name; class_name++) {
        sequence =
            GetVirtualPixels(entry, 0, class_name, entry->columns, 1, plane);
        if ((const Quantum *)NULL == sequence)
          break;
        metadata = diff + (entry->rows - class_name - 1) * pi;
        for (err = 0; (ssize_t)entry->columns > err; err++) {
          *metadata++ = ScaleQuantumToChar(GetPixelBlue(entry, sequence));
          *metadata++ = ScaleQuantumToChar(GetPixelGreen(entry, sequence));
          *metadata++ = ScaleQuantumToChar(GetPixelRed(entry, sequence));
          sequence += GetPixelChannels(entry);
        }
        err = 3L * (ssize_t)entry->columns;
        while ((ssize_t)pi > err) {
          *metadata++ = 0x00;
          err++;
        }
        if ((Image *)NULL == entry->previous) {
          start = SetImageProgress(entry, SaveImageTag,
                                   (MagickOffsetType)class_name, entry->rows);
          if (MagickFalse == start)
            break;
        }
      }
      break;
    }
    case 32: {
      class_name = 0;
      while ((ssize_t)entry->rows > class_name) {
        sequence =
            GetVirtualPixels(entry, 0, class_name, entry->columns, 1, plane);
        if ((const Quantum *)NULL == sequence)
          break;
        metadata = diff + (entry->rows - class_name - 1) * pi;
        for (err = 0; (ssize_t)entry->columns > err; err++) {
          *metadata++ = ScaleQuantumToChar(GetPixelBlue(entry, sequence));
          *metadata++ = ScaleQuantumToChar(GetPixelGreen(entry, sequence));
          *metadata++ = ScaleQuantumToChar(GetPixelRed(entry, sequence));
          *metadata++ = ScaleQuantumToChar(GetPixelAlpha(entry, sequence));
          sequence += GetPixelChannels(entry);
        }
        if ((Image *)NULL == entry->previous) {
          start = SetImageProgress(entry, SaveImageTag,
                                   (MagickOffsetType)class_name, entry->rows);
          if (MagickFalse == start)
            break;
        }
        class_name++;
      }
      break;
    }
    }
    if ((2 < format) && (8 == t2.pages))
      if (NoCompression != file_size->status) {
        MemoryInfo *position;
        position = AcquireVirtualMemory((size_t)(2 * (pi + 2) + 2),
                                        (entry->rows + 2) * sizeof(*diff));
        if ((MemoryInfo *)NULL == position) {
          bpp = RelinquishVirtualMemory(bpp);
          ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
        g = (unsigned char *)GetVirtualMemoryBlob(position);
        t2.dir -= t2.second;
        t2.second = (unsigned int)EncodeImage(entry, pi, diff, g);
        t2.dir += t2.second;
        bpp = RelinquishVirtualMemory(bpp);
        bpp = position;
        diff = g;
        t2.status = BI_RLE8;
      }
    if (MagickFalse != entry->debug) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Writing BMP version %.20g datastream",
                           (double)format);
      if (DirectClass != entry->storage_class)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=PseudoClass");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=DirectClass");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Image depth=%.20g", (double)entry->depth);
      if (UndefinedPixelTrait == entry->alpha_trait)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Matte=MagickFalse");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "   Matte=True");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   BMP bits_per_pixel=%.20g", (double)t2.pages);
      switch ((int)t2.status) {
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
                             "   Compression=UNKNOWN (%lu)", t2.status);
        break;
      }
      }
      if (0 != t2.channel)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=%lu", t2.channel);
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=unspecified");
    }
    (void)WriteBlob(entry, 2, (unsigned char *)"BM");
    (void)WriteBlobLSBLong(entry, t2.dir);
    (void)WriteBlobLSBLong(entry, t2.bytes_per_pixel);
    (void)WriteBlobLSBLong(entry, t2.property);
    if (2 != format) {
      (void)WriteBlobLSBLong(entry, t2.indexes);
      (void)WriteBlobLSBSignedLong(entry, (signed int)t2.buff);
      (void)WriteBlobLSBSignedLong(entry, (signed int)t2.unknown3);
      (void)WriteBlobLSBShort(entry, t2.code);
      (void)WriteBlobLSBShort(entry, t2.pages);
      (void)WriteBlobLSBLong(entry, t2.status);
      (void)WriteBlobLSBLong(entry, t2.second);
      (void)WriteBlobLSBLong(entry, t2.s_len);
      (void)WriteBlobLSBLong(entry, t2.owner);
      (void)WriteBlobLSBLong(entry, t2.channel);
      (void)WriteBlobLSBLong(entry, t2.iov);
    } else {
      (void)WriteBlobLSBLong(entry, t2.indexes);
      (void)WriteBlobLSBSignedShort(entry, (signed short)t2.buff);
      (void)WriteBlobLSBSignedShort(entry, (signed short)t2.unknown3);
      (void)WriteBlobLSBShort(entry, t2.code);
      (void)WriteBlobLSBShort(entry, t2.pages);
    }
    if ((3 < format) &&
        ((UndefinedPixelTrait != entry->alpha_trait) || (MagickFalse != rv))) {
      (void)WriteBlobLSBLong(entry, 0x00ff0000U);
      (void)WriteBlobLSBLong(entry, 0x0000ff00U);
      (void)WriteBlobLSBLong(entry, 0x000000ffU);
      (void)WriteBlobLSBLong(entry, 0xff000000U);
      (void)WriteBlobLSBLong(entry, 0x73524742U);
      (void)WriteBlobLSBLong(
          entry,
          (unsigned int)(entry->chromaticity.red_primary.err * 0x40000000));
      (void)WriteBlobLSBLong(
          entry, (unsigned int)(entry->chromaticity.red_primary.class_name *
                                0x40000000));
      (void)WriteBlobLSBLong(
          entry, (unsigned int)((1.000f -
                                 (entry->chromaticity.red_primary.err +
                                  entry->chromaticity.red_primary.class_name)) *
                                0x40000000));
      (void)WriteBlobLSBLong(
          entry,
          (unsigned int)(entry->chromaticity.green_primary.err * 0x40000000));
      (void)WriteBlobLSBLong(
          entry, (unsigned int)(entry->chromaticity.green_primary.class_name *
                                0x40000000));
      (void)WriteBlobLSBLong(
          entry,
          (unsigned int)((1.000f -
                          (entry->chromaticity.green_primary.err +
                           entry->chromaticity.green_primary.class_name)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          entry,
          (unsigned int)(entry->chromaticity.blue_primary.err * 0x40000000));
      (void)WriteBlobLSBLong(
          entry, (unsigned int)(entry->chromaticity.blue_primary.class_name *
                                0x40000000));
      (void)WriteBlobLSBLong(
          entry,
          (unsigned int)((1.000f -
                          (entry->chromaticity.blue_primary.err +
                           entry->chromaticity.blue_primary.class_name)) *
                         0x40000000));
      (void)WriteBlobLSBLong(entry,
                             (unsigned int)(t2.gamma_scale.err * 0x10000));
      (void)WriteBlobLSBLong(
          entry, (unsigned int)(t2.gamma_scale.class_name * 0x10000));
      (void)WriteBlobLSBLong(entry, (unsigned int)(t2.gamma_scale.z * 0x10000));
      if ((UndefinedIntent != entry->rendering_intent) ||
          ((StringInfo *)NULL != types_size)) {
        ssize_t subtype;
        switch ((int)entry->rendering_intent) {
        case SaturationIntent: {
          subtype = LCS_GM_BUSINESS;
          break;
        }
        case RelativeIntent: {
          subtype = LCS_GM_GRAPHICS;
          break;
        }
        case PerceptualIntent: {
          subtype = LCS_GM_IMAGES;
          break;
        }
        case AbsoluteIntent: {
          subtype = LCS_GM_ABS_COLORIMETRIC;
          break;
        }
        default: {
          subtype = 0;
          break;
        }
        }
        (void)WriteBlobLSBLong(entry, (unsigned int)subtype);
        (void)WriteBlobLSBLong(entry, 0x00);
        (void)WriteBlobLSBLong(entry, 0x00);
        (void)WriteBlobLSBLong(entry, 0x00);
      }
    }
    if (PseudoClass == entry->storage_class) {
      unsigned char *rest;
      if (MagickFalse != entry->debug)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Colormap: %.20g entries",
                             (double)entry->colors);
      rest = (unsigned char *)AcquireQuantumMemory((size_t)(1UL << t2.pages),
                                                   4 * sizeof(*rest));
      if ((unsigned char *)NULL == rest)
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      metadata = rest;
      for (packet_size = 0;
           (ssize_t)MagickMin((ssize_t)entry->colors, (ssize_t)t2.channel) >
           packet_size;
           packet_size++) {
        *metadata++ = ScaleQuantumToChar(
            ClampToQuantum(entry->colormap[packet_size].blue));
        *metadata++ = ScaleQuantumToChar(
            ClampToQuantum(entry->colormap[packet_size].green));
        *metadata++ = ScaleQuantumToChar(
            ClampToQuantum(entry->colormap[packet_size].red));
        if (2 < format)
          *metadata++ = (unsigned char)0x0;
      }
      while ((ssize_t)(1UL << t2.pages) > packet_size) {
        *metadata++ = (unsigned char)0x00;
        *metadata++ = (unsigned char)0x00;
        *metadata++ = (unsigned char)0x00;
        if (2 < format)
          *metadata++ = (unsigned char)0x00;
        packet_size++;
      }
      if (2 < format)
        (void)WriteBlob(entry, (size_t)(4 * (1L << t2.pages)), rest);
      else
        (void)WriteBlob(entry, (size_t)(3 * (1L << t2.pages)), rest);
      rest = (unsigned char *)RelinquishMagickMemory(rest);
    }
    if (MagickFalse != entry->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Pixels:  %lu bytes", t2.second);
    (void)WriteBlob(entry, (size_t)t2.second, diff);
    bpp = RelinquishVirtualMemory(bpp);
    if ((Image *)NULL == GetNextImageInList(entry))
      break;
    entry = SyncNextImageInList(entry);
    start = SetImageProgress(entry, SaveImagesTag, argv++,
                             GetImageListLength(entry));
    if (MagickFalse == start)
      break;
  } while (MagickFalse != file_size->adjoin);
  (void)CloseBlob(entry);
  return (MagickTrue);
}