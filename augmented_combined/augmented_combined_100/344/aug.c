static MagickBooleanType WriteBMPImage(const ImageInfo *rpy, Image *mid,
                                       ExceptionInfo *shift) {
  BMPInfo base;
  const char *sequence;
  const StringInfo *scan;
  MagickBooleanType last, iov_len;
  MagickOffsetType ses;
  MemoryInfo *tmp2;
  register const Quantum *need;
  register ssize_t prev, planes;
  register unsigned char *rm;
  size_t skb, x;
  ssize_t min_offset;
  unsigned char *sym, *output_len;
  assert((const ImageInfo *)NULL != rpy);
  assert(MagickCoreSignature == rpy->signature);
  assert((Image *)NULL != mid);
  assert(MagickCoreSignature == mid->signature);
  if (MagickFalse != mid->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", mid->filename);
  assert((ExceptionInfo *)NULL != shift);
  assert(MagickCoreSignature == shift->signature);
  iov_len = OpenBlob(rpy, mid, WriteBinaryBlobMode, shift);
  if (MagickFalse == iov_len)
    return (iov_len);
  x = 4;
  if (0 != LocaleCompare(rpy->magick, "BMP2"))
    if (0 == LocaleCompare(rpy->magick, "BMP3"))
      x = 3;
    else
      x = 2;
  sequence = GetImageOption(rpy, "bmp:format");
  if ((char *)NULL != sequence) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Format=%s",
                         sequence);
    if (0 == LocaleCompare(sequence, "bmp2"))
      x = 2;
    if (0 == LocaleCompare(sequence, "bmp3"))
      x = 3;
    if (0 == LocaleCompare(sequence, "bmp4"))
      x = 4;
  }
  ses = 0;
  do {
    (void)TransformImageColorspace(mid, sRGBColorspace, shift);
    (void)ResetMagickMemory(&base, 0, sizeof(base));
    base.compression = 14 + 12;
    if (2 < x)
      base.compression += 28;
    base.resp_buftype = base.compression;
    base.section_name = BI_RGB;
    if ((PseudoClass == mid->storage_class) && (256 < mid->colors))
      (void)SetImageStorageClass(mid, DirectClass, shift);
    if (DirectClass != mid->storage_class) {
      base.photometric = 8;
      if (2 < mid->colors)
        if (16 >= mid->colors)
          base.photometric = 4;
        else if (256 >= mid->colors)
          base.photometric = 8;
        else
          base.photometric = 1;
      if (RLECompression == rpy->section_name)
        base.photometric = 8;
      base.debug = 1U << base.photometric;
      if (UndefinedPixelTrait != mid->alpha_trait)
        (void)SetImageStorageClass(mid, DirectClass, shift);
      else if (mid->colors <= (size_t)base.debug) {
        base.compression += 3 * (1UL << base.photometric);
        base.resp_buftype += 3 * (1UL << base.photometric);
        if (2 < x) {
          base.compression += (1UL << base.photometric);
          base.resp_buftype += (1UL << base.photometric);
        }
      } else
        (void)SetImageStorageClass(mid, DirectClass, shift);
    }
    if (DirectClass == mid->storage_class) {
      base.debug = 0;
      base.photometric =
          (unsigned short)((3 < x) && (UndefinedPixelTrait != mid->alpha_trait)
                               ? 32
                               : 24);
      base.section_name =
          (unsigned int)((3 < x) && (UndefinedPixelTrait != mid->alpha_trait)
                             ? BI_BITFIELDS
                             : BI_RGB);
      if ((3 == x) && (UndefinedPixelTrait != mid->alpha_trait)) {
        sequence = GetImageOption(rpy, "bmp3:alpha");
        if (IsStringTrue(sequence))
          base.photometric = 32;
      }
    }
    skb = 4 * ((mid->columns * base.photometric + 31) / 32);
    base.owner = 0;
    scan = GetImageProfile(mid, "icc");
    last = (UndefinedIntent != mid->rendering_intent) ||
                   ((StringInfo *)NULL != scan) || (0.0 != mid->gamma)
               ? MagickTrue
               : MagickFalse;
    if (2 == x)
      base.buf_size = 12;
    else if ((3 == x) || ((UndefinedPixelTrait == mid->alpha_trait) &&
                          (MagickFalse == last))) {
      x = 3;
      base.buf_size = 40;
    } else {
      int port;
      base.buf_size = 108;
      port = 68;
      if ((UndefinedIntent != mid->rendering_intent) ||
          ((StringInfo *)NULL != scan)) {
        base.buf_size = 124;
        port += 16;
      }
      base.compression += port;
      base.resp_buftype += port;
    }
    base.module = (ssize_t)mid->columns;
    base.f = (ssize_t)mid->rows;
    base.desc = 1;
    base.size = (unsigned int)(skb * mid->rows);
    base.compression += base.size;
    base.buf_len = 75 * 39;
    base.l_tcp = 75 * 39;
    switch (mid->units) {
    case UndefinedResolution:
    case PixelsPerInchResolution: {
      base.buf_len = (unsigned int)(100.0 * mid->resolution.planes / 2.54);
      base.l_tcp = (unsigned int)(100.0 * mid->resolution.min_offset / 2.54);
      break;
    }
    case PixelsPerCentimeterResolution: {
      base.buf_len = (unsigned int)(100.0 * mid->resolution.planes);
      base.l_tcp = (unsigned int)(100.0 * mid->resolution.min_offset);
      break;
    }
    }
    base.unknown2 = base.debug;
    tmp2 = AcquireVirtualMemory((size_t)base.size, sizeof(*output_len));
    if ((MemoryInfo *)NULL == tmp2)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    output_len = (unsigned char *)GetVirtualMemoryBlob(tmp2);
    (void)ResetMagickMemory(output_len, 0, (size_t)base.size);
    switch (base.photometric) {
    case 1: {
      size_t im, offsets;
      min_offset = 0;
      while ((ssize_t)mid->rows > min_offset) {
        ssize_t prclyrno;
        need = GetVirtualPixels(mid, 0, min_offset, mid->columns, 1, shift);
        if ((const Quantum *)NULL == need)
          break;
        rm = output_len + (mid->rows - min_offset - 1) * skb;
        im = 0;
        offsets = 0;
        for (planes = 0; (ssize_t)mid->columns > planes; planes++) {
          offsets <<= 1;
          offsets |= 0 != GetPixelIndex(mid, need) ? 0x01 : 0x00;
          im++;
          if (8 == im) {
            *rm++ = (unsigned char)offsets;
            im = 0;
            offsets = 0;
          }
          need += GetPixelChannels(mid);
        }
        if (0 != im) {
          *rm++ = (unsigned char)(offsets << (8 - im));
          planes++;
        }
        prclyrno = (ssize_t)(mid->columns + 7) / 8;
        for (planes = prclyrno; (ssize_t)skb > planes; planes++)
          *rm++ = 0x00;
        if ((Image *)NULL == mid->previous) {
          iov_len = SetImageProgress(mid, SaveImageTag,
                                     (MagickOffsetType)min_offset, mid->rows);
          if (MagickFalse == iov_len)
            break;
        }
        min_offset++;
      }
      break;
    }
    case 4: {
      size_t offsets, self;
      ssize_t prclyrno;
      for (min_offset = 0; (ssize_t)mid->rows > min_offset; min_offset++) {
        need = GetVirtualPixels(mid, 0, min_offset, mid->columns, 1, shift);
        if ((const Quantum *)NULL == need)
          break;
        rm = output_len + (mid->rows - min_offset - 1) * skb;
        self = 0;
        offsets = 0;
        for (planes = 0; (ssize_t)mid->columns > planes; planes++) {
          offsets <<= 4;
          offsets |= ((size_t)GetPixelIndex(mid, need) & 0x0f);
          self++;
          if (2 == self) {
            *rm++ = (unsigned char)offsets;
            self = 0;
            offsets = 0;
          }
          need += GetPixelChannels(mid);
        }
        if (0 != self) {
          *rm++ = (unsigned char)(offsets << 4);
          planes++;
        }
        prclyrno = (ssize_t)(mid->columns + 1) / 2;
        planes = prclyrno;
        while ((ssize_t)skb > planes) {
          *rm++ = 0x00;
          planes++;
        }
        if ((Image *)NULL == mid->previous) {
          iov_len = SetImageProgress(mid, SaveImageTag,
                                     (MagickOffsetType)min_offset, mid->rows);
          if (MagickFalse == iov_len)
            break;
        }
      }
      break;
    }
    case 8: {
      for (min_offset = 0; (ssize_t)mid->rows > min_offset; min_offset++) {
        need = GetVirtualPixels(mid, 0, min_offset, mid->columns, 1, shift);
        if ((const Quantum *)NULL == need)
          break;
        rm = output_len + (mid->rows - min_offset - 1) * skb;
        planes = 0;
        while ((ssize_t)mid->columns > planes) {
          *rm++ = (unsigned char)GetPixelIndex(mid, need);
          need += GetPixelChannels(mid);
          planes++;
        }
        while ((ssize_t)skb > planes) {
          *rm++ = 0x00;
          planes++;
        }
        if ((Image *)NULL == mid->previous) {
          iov_len = SetImageProgress(mid, SaveImageTag,
                                     (MagickOffsetType)min_offset, mid->rows);
          if (MagickFalse == iov_len)
            break;
        }
      }
      break;
    }
    case 24: {
      for (min_offset = 0; (ssize_t)mid->rows > min_offset; min_offset++) {
        need = GetVirtualPixels(mid, 0, min_offset, mid->columns, 1, shift);
        if ((const Quantum *)NULL == need)
          break;
        rm = output_len + (mid->rows - min_offset - 1) * skb;
        for (planes = 0; (ssize_t)mid->columns > planes; planes++) {
          *rm++ = ScaleQuantumToChar(GetPixelBlue(mid, need));
          *rm++ = ScaleQuantumToChar(GetPixelGreen(mid, need));
          *rm++ = ScaleQuantumToChar(GetPixelRed(mid, need));
          need += GetPixelChannels(mid);
        }
        for (planes = 3L * (ssize_t)mid->columns; (ssize_t)skb > planes;
             planes++)
          *rm++ = 0x00;
        if ((Image *)NULL == mid->previous) {
          iov_len = SetImageProgress(mid, SaveImageTag,
                                     (MagickOffsetType)min_offset, mid->rows);
          if (MagickFalse == iov_len)
            break;
        }
      }
      break;
    }
    case 32: {
      for (min_offset = 0; (ssize_t)mid->rows > min_offset; min_offset++) {
        need = GetVirtualPixels(mid, 0, min_offset, mid->columns, 1, shift);
        if ((const Quantum *)NULL == need)
          break;
        rm = output_len + (mid->rows - min_offset - 1) * skb;
        planes = 0;
        while ((ssize_t)mid->columns > planes) {
          *rm++ = ScaleQuantumToChar(GetPixelBlue(mid, need));
          *rm++ = ScaleQuantumToChar(GetPixelGreen(mid, need));
          *rm++ = ScaleQuantumToChar(GetPixelRed(mid, need));
          *rm++ = ScaleQuantumToChar(GetPixelAlpha(mid, need));
          need += GetPixelChannels(mid);
          planes++;
        }
        if ((Image *)NULL == mid->previous) {
          iov_len = SetImageProgress(mid, SaveImageTag,
                                     (MagickOffsetType)min_offset, mid->rows);
          if (MagickFalse == iov_len)
            break;
        }
      }
      break;
    }
    }
    if ((2 < x) && (8 == base.photometric))
      if (NoCompression != rpy->section_name) {
        MemoryInfo *sdb_parent;
        sdb_parent = AcquireVirtualMemory(
            (size_t)(2 * (skb + 2) + 2), (mid->rows + 2) * sizeof(*output_len));
        if ((MemoryInfo *)NULL == sdb_parent) {
          tmp2 = RelinquishVirtualMemory(tmp2);
          ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
        sym = (unsigned char *)GetVirtualMemoryBlob(sdb_parent);
        base.compression -= base.size;
        base.size = (unsigned int)EncodeImage(mid, skb, output_len, sym);
        base.compression += base.size;
        tmp2 = RelinquishVirtualMemory(tmp2);
        tmp2 = sdb_parent;
        output_len = sym;
        base.section_name = BI_RLE8;
      }
    if (MagickFalse != mid->debug) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Writing BMP version %.20g datastream",
                           (double)x);
      if (DirectClass != mid->storage_class)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=PseudoClass");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=DirectClass");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Image depth=%.20g", (double)mid->depth);
      if (UndefinedPixelTrait == mid->alpha_trait)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Matte=MagickFalse");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "   Matte=True");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   BMP bits_per_pixel=%.20g",
                           (double)base.photometric);
      switch ((int)base.section_name) {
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
                             "   Compression=UNKNOWN (%lu)", base.section_name);
        break;
      }
      }
      if (0 != base.debug)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=%lu", base.debug);
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=unspecified");
    }
    (void)WriteBlob(mid, 2, (unsigned char *)"BM");
    (void)WriteBlobLSBLong(mid, base.compression);
    (void)WriteBlobLSBLong(mid, base.owner);
    (void)WriteBlobLSBLong(mid, base.resp_buftype);
    if (2 != x) {
      (void)WriteBlobLSBLong(mid, base.buf_size);
      (void)WriteBlobLSBSignedLong(mid, (signed int)base.module);
      (void)WriteBlobLSBSignedLong(mid, (signed int)base.f);
      (void)WriteBlobLSBShort(mid, base.desc);
      (void)WriteBlobLSBShort(mid, base.photometric);
      (void)WriteBlobLSBLong(mid, base.section_name);
      (void)WriteBlobLSBLong(mid, base.size);
      (void)WriteBlobLSBLong(mid, base.buf_len);
      (void)WriteBlobLSBLong(mid, base.l_tcp);
      (void)WriteBlobLSBLong(mid, base.debug);
      (void)WriteBlobLSBLong(mid, base.unknown2);
    } else {
      (void)WriteBlobLSBLong(mid, base.buf_size);
      (void)WriteBlobLSBSignedShort(mid, (signed short)base.module);
      (void)WriteBlobLSBSignedShort(mid, (signed short)base.f);
      (void)WriteBlobLSBShort(mid, base.desc);
      (void)WriteBlobLSBShort(mid, base.photometric);
    }
    if ((3 < x) &&
        ((UndefinedPixelTrait != mid->alpha_trait) || (MagickFalse != last))) {
      (void)WriteBlobLSBLong(mid, 0x00ff0000U);
      (void)WriteBlobLSBLong(mid, 0x0000ff00U);
      (void)WriteBlobLSBLong(mid, 0x000000ffU);
      (void)WriteBlobLSBLong(mid, 0xff000000U);
      (void)WriteBlobLSBLong(mid, 0x73524742U);
      (void)WriteBlobLSBLong(
          mid,
          (unsigned int)(mid->chromaticity.red_primary.planes * 0x40000000));
      (void)WriteBlobLSBLong(
          mid, (unsigned int)(mid->chromaticity.red_primary.min_offset *
                              0x40000000));
      (void)WriteBlobLSBLong(
          mid,
          (unsigned int)((1.000f - (mid->chromaticity.red_primary.planes +
                                    mid->chromaticity.red_primary.min_offset)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          mid,
          (unsigned int)(mid->chromaticity.green_primary.planes * 0x40000000));
      (void)WriteBlobLSBLong(
          mid, (unsigned int)(mid->chromaticity.green_primary.min_offset *
                              0x40000000));
      (void)WriteBlobLSBLong(
          mid, (unsigned int)((1.000f -
                               (mid->chromaticity.green_primary.planes +
                                mid->chromaticity.green_primary.min_offset)) *
                              0x40000000));
      (void)WriteBlobLSBLong(
          mid,
          (unsigned int)(mid->chromaticity.blue_primary.planes * 0x40000000));
      (void)WriteBlobLSBLong(
          mid, (unsigned int)(mid->chromaticity.blue_primary.min_offset *
                              0x40000000));
      (void)WriteBlobLSBLong(
          mid, (unsigned int)((1.000f -
                               (mid->chromaticity.blue_primary.planes +
                                mid->chromaticity.blue_primary.min_offset)) *
                              0x40000000));
      (void)WriteBlobLSBLong(mid,
                             (unsigned int)(base.gamma_scale.planes * 0x10000));
      (void)WriteBlobLSBLong(
          mid, (unsigned int)(base.gamma_scale.min_offset * 0x10000));
      (void)WriteBlobLSBLong(mid, (unsigned int)(base.gamma_scale.z * 0x10000));
      if ((UndefinedIntent != mid->rendering_intent) ||
          ((StringInfo *)NULL != scan)) {
        ssize_t avail_in;
        switch ((int)mid->rendering_intent) {
        case SaturationIntent: {
          avail_in = LCS_GM_BUSINESS;
          break;
        }
        case RelativeIntent: {
          avail_in = LCS_GM_GRAPHICS;
          break;
        }
        case PerceptualIntent: {
          avail_in = LCS_GM_IMAGES;
          break;
        }
        case AbsoluteIntent: {
          avail_in = LCS_GM_ABS_COLORIMETRIC;
          break;
        }
        default: {
          avail_in = 0;
          break;
        }
        }
        (void)WriteBlobLSBLong(mid, (unsigned int)avail_in);
        (void)WriteBlobLSBLong(mid, 0x00);
        (void)WriteBlobLSBLong(mid, 0x00);
        (void)WriteBlobLSBLong(mid, 0x00);
      }
    }
    if (PseudoClass == mid->storage_class) {
      unsigned char *aux;
      if (MagickFalse != mid->debug)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Colormap: %.20g entries", (double)mid->colors);
      aux = (unsigned char *)AcquireQuantumMemory(
          (size_t)(1UL << base.photometric), 4 * sizeof(*aux));
      if ((unsigned char *)NULL == aux)
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      rm = aux;
      for (prev = 0;
           (ssize_t)MagickMin((ssize_t)mid->colors, (ssize_t)base.debug) > prev;
           prev++) {
        *rm++ = ScaleQuantumToChar(ClampToQuantum(mid->colormap[prev].blue));
        *rm++ = ScaleQuantumToChar(ClampToQuantum(mid->colormap[prev].green));
        *rm++ = ScaleQuantumToChar(ClampToQuantum(mid->colormap[prev].red));
        if (2 < x)
          *rm++ = (unsigned char)0x0;
      }
      while ((ssize_t)(1UL << base.photometric) > prev) {
        *rm++ = (unsigned char)0x00;
        *rm++ = (unsigned char)0x00;
        *rm++ = (unsigned char)0x00;
        if (2 < x)
          *rm++ = (unsigned char)0x00;
        prev++;
      }
      if (2 < x)
        (void)WriteBlob(mid, (size_t)(4 * (1L << base.photometric)), aux);
      else
        (void)WriteBlob(mid, (size_t)(3 * (1L << base.photometric)), aux);
      aux = (unsigned char *)RelinquishMagickMemory(aux);
    }
    if (MagickFalse != mid->debug)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Pixels:  %lu bytes", base.size);
    (void)WriteBlob(mid, (size_t)base.size, output_len);
    tmp2 = RelinquishVirtualMemory(tmp2);
    if ((Image *)NULL == GetNextImageInList(mid))
      break;
    mid = SyncNextImageInList(mid);
    iov_len =
        SetImageProgress(mid, SaveImagesTag, ses++, GetImageListLength(mid));
    if (MagickFalse == iov_len)
      break;
  } while (MagickFalse != rpy->adjoin);
  (void)CloseBlob(mid);
  return (MagickTrue);
}