static MagickBooleanType WriteBMPImage(const ImageInfo *link_shdr, Image *gb,
                                       ExceptionInfo *progress) {
  BMPInfo mm;
  const char *map;
  const StringInfo *out_len;
  MagickBooleanType res, group;
  MagickOffsetType sgnd;
  MemoryInfo *pair;
  register const Quantum *depth;
  register ssize_t rec, range;
  register unsigned char *second;
  size_t bpp, pixel_info;
  ssize_t params;
  unsigned char *last, *csum; /*
Open output image file.
*/
  assert(link_shdr != (const ImageInfo *)NULL);
  assert(link_shdr->signature == MagickCoreSignature);
  assert(gb != (Image *)NULL);
  assert(gb->signature == MagickCoreSignature);
  if (gb->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", gb->filename);
  assert(progress != (ExceptionInfo *)NULL);
  assert(progress->signature == MagickCoreSignature);
  group = OpenBlob(link_shdr, gb, WriteBinaryBlobMode, progress);
  if (group == MagickFalse)
    return (group);
  pixel_info = 4;
  if (LocaleCompare(link_shdr->magick, "BMP2") == 0)
    pixel_info = 2;
  else if (LocaleCompare(link_shdr->magick, "BMP3") == 0)
    pixel_info = 3;
  map = GetImageOption(link_shdr, "bmp:format");
  if (map != (char *)NULL) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Format=%s", map);
    if (LocaleCompare(map, "bmp2") == 0)
      pixel_info = 2;
    if (LocaleCompare(map, "bmp3") == 0)
      pixel_info = 3;
    if (LocaleCompare(map, "bmp4") == 0)
      pixel_info = 4;
  }
  sgnd = 0;
  do { /*
Initialize BMP raster file header.
*/
    (void)TransformImageColorspace(gb, sRGBColorspace, progress);
    (void)ResetMagickMemory(&mm, 0, sizeof(mm));
    mm.q = 14 + 12;
    if (pixel_info > 2)
      mm.q += 28;
    mm.x = mm.q;
    mm.size_offset = BI_RGB;
    if ((gb->storage_class == PseudoClass) && (gb->colors > 256))
      (void)SetImageStorageClass(gb, DirectClass, progress);
    if (gb->storage_class != DirectClass) { /*
Colormapped BMP raster.
*/
      mm.prev = 8;
      if (gb->colors <= 2)
        mm.prev = 1;
      else if (gb->colors <= 16)
        mm.prev = 4;
      else if (gb->colors <= 256)
        mm.prev = 8;
      if (link_shdr->size_offset == RLECompression)
        mm.prev = 8;
      mm.signature = 1U << mm.prev;
      if (gb->alpha_trait != UndefinedPixelTrait)
        (void)SetImageStorageClass(gb, DirectClass, progress);
      else if ((size_t)mm.signature < gb->colors)
        (void)SetImageStorageClass(gb, DirectClass, progress);
      else {
        mm.q += 3 * (1UL << mm.prev);
        mm.x += 3 * (1UL << mm.prev);
        if (pixel_info > 2) {
          mm.q += (1UL << mm.prev);
          mm.x += (1UL << mm.prev);
        }
      }
    }
    if (gb->storage_class == DirectClass) { /*
Full color BMP raster.
*/
      mm.signature = 0;
      mm.prev = (unsigned short)((pixel_info > 3) && (gb->alpha_trait !=
                                                      UndefinedPixelTrait)
                                     ? 32
                                     : 24);
      mm.size_offset = (unsigned int)((pixel_info > 3) && (gb->alpha_trait !=
                                                           UndefinedPixelTrait)
                                          ? BI_BITFIELDS
                                          : BI_RGB);
      if ((pixel_info == 3) && (gb->alpha_trait != UndefinedPixelTrait)) {
        map = GetImageOption(link_shdr, "bmp3:alpha");
        if (IsStringTrue(map))
          mm.prev = 32;
      }
    }
    bpp = 4 * ((gb->columns * mm.prev + 31) / 32);
    mm.next_out = 0;
    out_len = GetImageProfile(gb, "icc");
    res = (gb->rendering_intent != UndefinedIntent) ||
                  (out_len != (StringInfo *)NULL) || (gb->gamma != 0.0)
              ? MagickTrue
              : MagickFalse;
    if (pixel_info == 2)
      mm.op = 12;
    else if ((pixel_info == 3) || ((gb->alpha_trait == UndefinedPixelTrait) &&
                                   (res == MagickFalse))) {
      pixel_info = 3;
      mm.op = 40;
    } else {
      int tid;
      mm.op = 108;
      tid = 68;
      if ((gb->rendering_intent != UndefinedIntent) ||
          (out_len != (StringInfo *)NULL)) {
        mm.op = 124;
        tid += 16;
      }
      mm.q += tid;
      mm.x += tid;
    }
    mm.mem = (ssize_t)gb->columns;
    mm.shdr = (ssize_t)gb->rows;
    mm.parameters = 1;
    mm.prclyrno = (unsigned int)(bpp * gb->rows);
    mm.q += mm.prclyrno;
    mm.msg = 75 * 39;
    mm.rotated_image = 75 * 39;
    switch (gb->units) {
    case UndefinedResolution:
    case PixelsPerInchResolution: {
      mm.msg = (unsigned int)(100.0 * gb->resolution.range / 2.54);
      mm.rotated_image = (unsigned int)(100.0 * gb->resolution.params / 2.54);
      break;
    }
    case PixelsPerCentimeterResolution: {
      mm.msg = (unsigned int)(100.0 * gb->resolution.range);
      mm.rotated_image = (unsigned int)(100.0 * gb->resolution.params);
      break;
    }
    }
    mm.red = mm.signature; /*
Convert MIFF to BMP raster pixels.
*/
    pair = AcquireVirtualMemory((size_t)mm.prclyrno, sizeof(*csum));
    if (pair == (MemoryInfo *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    csum = (unsigned char *)GetVirtualMemoryBlob(pair);
    (void)ResetMagickMemory(csum, 0, (size_t)mm.prclyrno);
    switch (mm.prev) {
    case 1: {
      size_t opaque, proto; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (params = 0; params < (ssize_t)gb->rows; params++) {
        ssize_t cur;
        depth = GetVirtualPixels(gb, 0, params, gb->columns, 1, progress);
        if (depth == (const Quantum *)NULL)
          break;
        second = csum + (gb->rows - params - 1) * bpp;
        opaque = 0;
        proto = 0;
        for (range = 0; range < (ssize_t)gb->columns; range++) {
          proto <<= 1;
          proto |= GetPixelIndex(gb, depth) != 0 ? 0x01 : 0x00;
          opaque++;
          if (opaque == 8) {
            *second++ = (unsigned char)proto;
            opaque = 0;
            proto = 0;
          }
          depth += GetPixelChannels(gb);
        }
        if (opaque != 0) {
          *second++ = (unsigned char)(proto << (8 - opaque));
          range++;
        }
        cur = (ssize_t)(gb->columns + 7) / 8;
        for (range = cur; range < (ssize_t)bpp; range++)
          *second++ = 0x00;
        if (gb->previous == (Image *)NULL) {
          group = SetImageProgress(gb, SaveImageTag, (MagickOffsetType)params,
                                   gb->rows);
          if (group == MagickFalse)
            break;
        }
      }
      break;
    }
    case 4: {
      size_t proto, size_t;
      ssize_t cur; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (params = 0; params < (ssize_t)gb->rows; params++) {
        depth = GetVirtualPixels(gb, 0, params, gb->columns, 1, progress);
        if (depth == (const Quantum *)NULL)
          break;
        second = csum + (gb->rows - params - 1) * bpp;
        size_t = 0;
        proto = 0;
        for (range = 0; range < (ssize_t)gb->columns; range++) {
          proto <<= 4;
          proto |= ((size_t)GetPixelIndex(gb, depth) & 0x0f);
          size_t++;
          if (size_t == 2) {
            *second++ = (unsigned char)proto;
            size_t = 0;
            proto = 0;
          }
          depth += GetPixelChannels(gb);
        }
        if (size_t != 0) {
          *second++ = (unsigned char)(proto << 4);
          range++;
        }
        cur = (ssize_t)(gb->columns + 1) / 2;
        for (range = cur; range < (ssize_t)bpp; range++)
          *second++ = 0x00;
        if (gb->previous == (Image *)NULL) {
          group = SetImageProgress(gb, SaveImageTag, (MagickOffsetType)params,
                                   gb->rows);
          if (group == MagickFalse)
            break;
        }
      }
      break;
    }
    case 8: { /*
Convert PseudoClass packet to BMP pixel.
*/
      for (params = 0; params < (ssize_t)gb->rows; params++) {
        depth = GetVirtualPixels(gb, 0, params, gb->columns, 1, progress);
        if (depth == (const Quantum *)NULL)
          break;
        second = csum + (gb->rows - params - 1) * bpp;
        for (range = 0; range < (ssize_t)gb->columns; range++) {
          *second++ = (unsigned char)GetPixelIndex(gb, depth);
          depth += GetPixelChannels(gb);
        }
        for (; range < (ssize_t)bpp; range++)
          *second++ = 0x00;
        if (gb->previous == (Image *)NULL) {
          group = SetImageProgress(gb, SaveImageTag, (MagickOffsetType)params,
                                   gb->rows);
          if (group == MagickFalse)
            break;
        }
      }
      break;
    }
    case 24: { /*
Convert DirectClass packet to BMP BGR888.
*/
      for (params = 0; params < (ssize_t)gb->rows; params++) {
        depth = GetVirtualPixels(gb, 0, params, gb->columns, 1, progress);
        if (depth == (const Quantum *)NULL)
          break;
        second = csum + (gb->rows - params - 1) * bpp;
        for (range = 0; range < (ssize_t)gb->columns; range++) {
          *second++ = ScaleQuantumToChar(GetPixelBlue(gb, depth));
          *second++ = ScaleQuantumToChar(GetPixelGreen(gb, depth));
          *second++ = ScaleQuantumToChar(GetPixelRed(gb, depth));
          depth += GetPixelChannels(gb);
        }
        for (range = 3L * (ssize_t)gb->columns; range < (ssize_t)bpp; range++)
          *second++ = 0x00;
        if (gb->previous == (Image *)NULL) {
          group = SetImageProgress(gb, SaveImageTag, (MagickOffsetType)params,
                                   gb->rows);
          if (group == MagickFalse)
            break;
        }
      }
      break;
    }
    case 32: { /*
Convert DirectClass packet to ARGB8888 pixel.
*/
      for (params = 0; params < (ssize_t)gb->rows; params++) {
        depth = GetVirtualPixels(gb, 0, params, gb->columns, 1, progress);
        if (depth == (const Quantum *)NULL)
          break;
        second = csum + (gb->rows - params - 1) * bpp;
        for (range = 0; range < (ssize_t)gb->columns; range++) {
          *second++ = ScaleQuantumToChar(GetPixelBlue(gb, depth));
          *second++ = ScaleQuantumToChar(GetPixelGreen(gb, depth));
          *second++ = ScaleQuantumToChar(GetPixelRed(gb, depth));
          *second++ = ScaleQuantumToChar(GetPixelAlpha(gb, depth));
          depth += GetPixelChannels(gb);
        }
        if (gb->previous == (Image *)NULL) {
          group = SetImageProgress(gb, SaveImageTag, (MagickOffsetType)params,
                                   gb->rows);
          if (group == MagickFalse)
            break;
        }
      }
      break;
    }
    }
    if ((pixel_info > 2) && (mm.prev == 8))
      if (link_shdr->size_offset != NoCompression) {
        MemoryInfo *im; /*
Convert run-length encoded raster pixels.
*/
        im = AcquireVirtualMemory((size_t)(2 * (bpp + 2) + 2),
                                  (gb->rows + 2) * sizeof(*csum));
        if (im == (MemoryInfo *)NULL) {
          pair = RelinquishVirtualMemory(pair);
          ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
        last = (unsigned char *)GetVirtualMemoryBlob(im);
        mm.q -= mm.prclyrno;
        mm.prclyrno = (unsigned int)EncodeImage(gb, bpp, csum, last);
        mm.q += mm.prclyrno;
        pair = RelinquishVirtualMemory(pair);
        pair = im;
        csum = last;
        mm.size_offset = BI_RLE8;
      } /*
Write BMP for Windows, all versions, 14-byte header.
*/
    if (gb->debug != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Writing BMP version %.20g datastream",
                           (double)pixel_info);
      if (gb->storage_class == DirectClass)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=DirectClass");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=PseudoClass");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Image depth=%.20g", (double)gb->depth);
      if (gb->alpha_trait != UndefinedPixelTrait)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "   Matte=True");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Matte=MagickFalse");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   BMP bits_per_pixel=%.20g", (double)mm.prev);
      switch ((int)mm.size_offset) {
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
                             "   Compression=UNKNOWN (%lu)", mm.size_offset);
        break;
      }
      }
      if (mm.signature == 0)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=unspecified");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=%lu", mm.signature);
    }
    (void)WriteBlob(gb, 2, (unsigned char *)"BM");
    (void)WriteBlobLSBLong(gb, mm.q);
    (void)WriteBlobLSBLong(gb, mm.next_out); /* always 0 */
    (void)WriteBlobLSBLong(gb, mm.x);
    if (pixel_info == 2) { /*
Write 12-byte version 2 bitmap header.
*/
      (void)WriteBlobLSBLong(gb, mm.op);
      (void)WriteBlobLSBSignedShort(gb, (signed short)mm.mem);
      (void)WriteBlobLSBSignedShort(gb, (signed short)mm.shdr);
      (void)WriteBlobLSBShort(gb, mm.parameters);
      (void)WriteBlobLSBShort(gb, mm.prev);
    } else { /*
Write 40-byte version 3+ bitmap header.
*/
      (void)WriteBlobLSBLong(gb, mm.op);
      (void)WriteBlobLSBSignedLong(gb, (signed int)mm.mem);
      (void)WriteBlobLSBSignedLong(gb, (signed int)mm.shdr);
      (void)WriteBlobLSBShort(gb, mm.parameters);
      (void)WriteBlobLSBShort(gb, mm.prev);
      (void)WriteBlobLSBLong(gb, mm.size_offset);
      (void)WriteBlobLSBLong(gb, mm.prclyrno);
      (void)WriteBlobLSBLong(gb, mm.msg);
      (void)WriteBlobLSBLong(gb, mm.rotated_image);
      (void)WriteBlobLSBLong(gb, mm.signature);
      (void)WriteBlobLSBLong(gb, mm.red);
    }
    if ((pixel_info > 3) &&
        ((gb->alpha_trait != UndefinedPixelTrait) || (res != MagickFalse))) { /*
Write the rest of the 108-byte BMP Version 4 header.
*/
      (void)WriteBlobLSBLong(gb, 0x00ff0000U); /* Red mask */
      (void)WriteBlobLSBLong(gb, 0x0000ff00U); /* Green mask */
      (void)WriteBlobLSBLong(gb, 0x000000ffU); /* Blue mask */
      (void)WriteBlobLSBLong(gb, 0xff000000U); /* Alpha mask */
      (void)WriteBlobLSBLong(gb, 0x73524742U); /* sRGB */
      (void)WriteBlobLSBLong(
          gb, (unsigned int)(gb->chromaticity.red_primary.range * 0x40000000));
      (void)WriteBlobLSBLong(
          gb, (unsigned int)(gb->chromaticity.red_primary.params * 0x40000000));
      (void)WriteBlobLSBLong(
          gb, (unsigned int)((1.000f - (gb->chromaticity.red_primary.range +
                                        gb->chromaticity.red_primary.params)) *
                             0x40000000));
      (void)WriteBlobLSBLong(
          gb,
          (unsigned int)(gb->chromaticity.green_primary.range * 0x40000000));
      (void)WriteBlobLSBLong(
          gb,
          (unsigned int)(gb->chromaticity.green_primary.params * 0x40000000));
      (void)WriteBlobLSBLong(
          gb,
          (unsigned int)((1.000f - (gb->chromaticity.green_primary.range +
                                    gb->chromaticity.green_primary.params)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          gb, (unsigned int)(gb->chromaticity.blue_primary.range * 0x40000000));
      (void)WriteBlobLSBLong(
          gb,
          (unsigned int)(gb->chromaticity.blue_primary.params * 0x40000000));
      (void)WriteBlobLSBLong(
          gb, (unsigned int)((1.000f - (gb->chromaticity.blue_primary.range +
                                        gb->chromaticity.blue_primary.params)) *
                             0x40000000));
      (void)WriteBlobLSBLong(gb,
                             (unsigned int)(mm.gamma_scale.range * 0x10000));
      (void)WriteBlobLSBLong(gb,
                             (unsigned int)(mm.gamma_scale.params * 0x10000));
      (void)WriteBlobLSBLong(gb, (unsigned int)(mm.gamma_scale.z * 0x10000));
      if ((gb->rendering_intent != UndefinedIntent) ||
          (out_len != (StringInfo *)NULL)) {
        ssize_t rt;
        switch ((int)gb->rendering_intent) {
        case SaturationIntent: {
          rt = LCS_GM_BUSINESS;
          break;
        }
        case RelativeIntent: {
          rt = LCS_GM_GRAPHICS;
          break;
        }
        case PerceptualIntent: {
          rt = LCS_GM_IMAGES;
          break;
        }
        case AbsoluteIntent: {
          rt = LCS_GM_ABS_COLORIMETRIC;
          break;
        }
        default: {
          rt = 0;
          break;
        }
        }
        (void)WriteBlobLSBLong(gb, (unsigned int)rt);
        (void)WriteBlobLSBLong(gb, 0x00); /* dummy profile data */
        (void)WriteBlobLSBLong(gb, 0x00); /* dummy profile length */
        (void)WriteBlobLSBLong(gb, 0x00); /* reserved */
      }
    }
    if (gb->storage_class == PseudoClass) {
      unsigned char *version_number; /*
Dump colormap to file.
*/
      if (gb->debug != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Colormap: %.20g entries", (double)gb->colors);
      version_number = (unsigned char *)AcquireQuantumMemory(
          (size_t)(1UL << mm.prev), 4 * sizeof(*version_number));
      if (version_number == (unsigned char *)NULL)
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      second = version_number;
      for (rec = 0;
           rec < (ssize_t)MagickMin((ssize_t)gb->colors, (ssize_t)mm.signature);
           rec++) {
        *second++ = ScaleQuantumToChar(ClampToQuantum(gb->colormap[rec].blue));
        *second++ = ScaleQuantumToChar(ClampToQuantum(gb->colormap[rec].green));
        *second++ = ScaleQuantumToChar(ClampToQuantum(gb->colormap[rec].red));
        if (pixel_info > 2)
          *second++ = (unsigned char)0x0;
      }
      for (; rec < (ssize_t)(1UL << mm.prev); rec++) {
        *second++ = (unsigned char)0x00;
        *second++ = (unsigned char)0x00;
        *second++ = (unsigned char)0x00;
        if (pixel_info > 2)
          *second++ = (unsigned char)0x00;
      }
      if (pixel_info <= 2)
        (void)WriteBlob(gb, (size_t)(3 * (1L << mm.prev)), version_number);
      else
        (void)WriteBlob(gb, (size_t)(4 * (1L << mm.prev)), version_number);
      version_number = (unsigned char *)RelinquishMagickMemory(version_number);
    }
    if (gb->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Pixels:  %lu bytes", mm.prclyrno);
    (void)WriteBlob(gb, (size_t)mm.prclyrno, csum);
    pair = RelinquishVirtualMemory(pair);
    if (GetNextImageInList(gb) == (Image *)NULL)
      break;
    gb = SyncNextImageInList(gb);
    group = SetImageProgress(gb, SaveImagesTag, sgnd++, GetImageListLength(gb));
    if (group == MagickFalse)
      break;
  } while (link_shdr->adjoin != MagickFalse);
  (void)CloseBlob(gb);
  return (MagickTrue);
}