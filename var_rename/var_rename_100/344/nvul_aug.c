static MagickBooleanType WriteBMPImage(const ImageInfo *ret, Image *group,
                                       ExceptionInfo *handle) {
  BMPInfo tv;
  const char *map;
  const StringInfo *tv_sec;
  MagickBooleanType unpack_streams, pool;
  MagickOffsetType white_point;
  MemoryInfo *s_addr;
  register const Quantum *error;
  register ssize_t pos, trx0;
  register unsigned char *entry;
  size_t rq_iov, sdb_verdef;
  ssize_t mr;
  unsigned char *host_call, *vma; /*
Open output image file.
*/
  assert(ret != (const ImageInfo *)NULL);
  assert(ret->signature == MagickCoreSignature);
  assert(group != (Image *)NULL);
  assert(group->signature == MagickCoreSignature);
  if (group->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", group->filename);
  assert(handle != (ExceptionInfo *)NULL);
  assert(handle->signature == MagickCoreSignature);
  pool = OpenBlob(ret, group, WriteBinaryBlobMode, handle);
  if (pool == MagickFalse)
    return (pool);
  sdb_verdef = 4;
  if (LocaleCompare(ret->magick, "BMP2") == 0)
    sdb_verdef = 2;
  else if (LocaleCompare(ret->magick, "BMP3") == 0)
    sdb_verdef = 3;
  map = GetImageOption(ret, "bmp:format");
  if (map != (char *)NULL) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Format=%s", map);
    if (LocaleCompare(map, "bmp2") == 0)
      sdb_verdef = 2;
    if (LocaleCompare(map, "bmp3") == 0)
      sdb_verdef = 3;
    if (LocaleCompare(map, "bmp4") == 0)
      sdb_verdef = 4;
  }
  white_point = 0;
  do { /*
Initialize BMP raster file header.
*/
    (void)TransformImageColorspace(group, sRGBColorspace, handle);
    (void)ResetMagickMemory(&tv, 0, sizeof(tv));
    tv.w = 14 + 12;
    if (sdb_verdef > 2)
      tv.w += 28;
    tv.ss = tv.w;
    tv.stats = BI_RGB;
    if ((group->storage_class == PseudoClass) && (group->colors > 256))
      (void)SetImageStorageClass(group, DirectClass, handle);
    if (group->storage_class != DirectClass) { /*
Colormapped BMP raster.
*/
      tv.to = 8;
      if (group->colors <= 2)
        tv.to = 1;
      else if (group->colors <= 16)
        tv.to = 4;
      else if (group->colors <= 256)
        tv.to = 8;
      if (ret->stats == RLECompression)
        tv.to = 8;
      tv.pat = 1U << tv.to;
      if (group->alpha_trait != UndefinedPixelTrait)
        (void)SetImageStorageClass(group, DirectClass, handle);
      else if ((size_t)tv.pat < group->colors)
        (void)SetImageStorageClass(group, DirectClass, handle);
      else {
        tv.w += 3 * (1UL << tv.to);
        tv.ss += 3 * (1UL << tv.to);
        if (sdb_verdef > 2) {
          tv.w += (1UL << tv.to);
          tv.ss += (1UL << tv.to);
        }
      }
    }
    if (group->storage_class == DirectClass) { /*
Full color BMP raster.
*/
      tv.pat = 0;
      tv.to = (unsigned short)((sdb_verdef > 3) && (group->alpha_trait !=
                                                    UndefinedPixelTrait)
                                   ? 32
                                   : 24);
      tv.stats = (unsigned int)((sdb_verdef > 3) && (group->alpha_trait !=
                                                     UndefinedPixelTrait)
                                    ? BI_BITFIELDS
                                    : BI_RGB);
      if ((sdb_verdef == 3) && (group->alpha_trait != UndefinedPixelTrait)) {
        map = GetImageOption(ret, "bmp3:alpha");
        if (IsStringTrue(map))
          tv.to = 32;
      }
    }
    rq_iov = 4 * ((group->columns * tv.to + 31) / 32);
    tv.h = 0;
    tv_sec = GetImageProfile(group, "icc");
    unpack_streams = (group->rendering_intent != UndefinedIntent) ||
                             (tv_sec != (StringInfo *)NULL) ||
                             (group->gamma != 0.0)
                         ? MagickTrue
                         : MagickFalse;
    if (sdb_verdef == 2)
      tv.token = 12;
    else if ((sdb_verdef == 3) ||
             ((group->alpha_trait == UndefinedPixelTrait) &&
              (unpack_streams == MagickFalse))) {
      sdb_verdef = 3;
      tv.token = 40;
    } else {
      int offs;
      tv.token = 108;
      offs = 68;
      if ((group->rendering_intent != UndefinedIntent) ||
          (tv_sec != (StringInfo *)NULL)) {
        tv.token = 124;
        offs += 16;
      }
      tv.w += offs;
      tv.ss += offs;
    }
    if ((group->columns != (signed int)group->columns) ||
        (group->rows != (signed int)group->rows))
      ThrowWriterException(ImageError, "WidthOrHeightExceedsLimit");
    tv.mean = (ssize_t)group->columns;
    tv.properties = (ssize_t)group->rows;
    tv.image_view = 1;
    tv.net = (unsigned long)(rq_iov * group->rows);
    tv.w += tv.net;
    tv.table_id = 75 * 39;
    tv.f = 75 * 39;
    switch (group->units) {
    case UndefinedResolution:
    case PixelsPerInchResolution: {
      tv.table_id = (unsigned int)(100.0 * group->resolution.trx0 / 2.54);
      tv.f = (unsigned int)(100.0 * group->resolution.mr / 2.54);
      break;
    }
    case PixelsPerCentimeterResolution: {
      tv.table_id = (unsigned int)(100.0 * group->resolution.trx0);
      tv.f = (unsigned int)(100.0 * group->resolution.mr);
      break;
    }
    }
    tv.image = tv.pat; /*
Convert MIFF to BMP raster pixels.
*/
    s_addr = AcquireVirtualMemory((size_t)tv.net, sizeof(*vma));
    if (s_addr == (MemoryInfo *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
    vma = (unsigned char *)GetVirtualMemoryBlob(s_addr);
    (void)ResetMagickMemory(vma, 0, (size_t)tv.net);
    switch (tv.to) {
    case 1: {
      size_t m, proc; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (mr = 0; mr < (ssize_t)group->rows; mr++) {
        ssize_t data;
        error = GetVirtualPixels(group, 0, mr, group->columns, 1, handle);
        if (error == (const Quantum *)NULL)
          break;
        entry = vma + (group->rows - mr - 1) * rq_iov;
        m = 0;
        proc = 0;
        for (trx0 = 0; trx0 < (ssize_t)group->columns; trx0++) {
          proc <<= 1;
          proc |= GetPixelIndex(group, error) != 0 ? 0x01 : 0x00;
          m++;
          if (m == 8) {
            *entry++ = (unsigned char)proc;
            m = 0;
            proc = 0;
          }
          error += GetPixelChannels(group);
        }
        if (m != 0) {
          *entry++ = (unsigned char)(proc << (8 - m));
          trx0++;
        }
        data = (ssize_t)(group->columns + 7) / 8;
        for (trx0 = data; trx0 < (ssize_t)rq_iov; trx0++)
          *entry++ = 0x00;
        if (group->previous == (Image *)NULL) {
          pool = SetImageProgress(group, SaveImageTag, (MagickOffsetType)mr,
                                  group->rows);
          if (pool == MagickFalse)
            break;
        }
      }
      break;
    }
    case 4: {
      size_t proc, x;
      ssize_t data; /*
Convert PseudoClass image to a BMP monochrome image.
*/
      for (mr = 0; mr < (ssize_t)group->rows; mr++) {
        error = GetVirtualPixels(group, 0, mr, group->columns, 1, handle);
        if (error == (const Quantum *)NULL)
          break;
        entry = vma + (group->rows - mr - 1) * rq_iov;
        x = 0;
        proc = 0;
        for (trx0 = 0; trx0 < (ssize_t)group->columns; trx0++) {
          proc <<= 4;
          proc |= ((size_t)GetPixelIndex(group, error) & 0x0f);
          x++;
          if (x == 2) {
            *entry++ = (unsigned char)proc;
            x = 0;
            proc = 0;
          }
          error += GetPixelChannels(group);
        }
        if (x != 0) {
          *entry++ = (unsigned char)(proc << 4);
          trx0++;
        }
        data = (ssize_t)(group->columns + 1) / 2;
        for (trx0 = data; trx0 < (ssize_t)rq_iov; trx0++)
          *entry++ = 0x00;
        if (group->previous == (Image *)NULL) {
          pool = SetImageProgress(group, SaveImageTag, (MagickOffsetType)mr,
                                  group->rows);
          if (pool == MagickFalse)
            break;
        }
      }
      break;
    }
    case 8: { /*
Convert PseudoClass packet to BMP pixel.
*/
      for (mr = 0; mr < (ssize_t)group->rows; mr++) {
        error = GetVirtualPixels(group, 0, mr, group->columns, 1, handle);
        if (error == (const Quantum *)NULL)
          break;
        entry = vma + (group->rows - mr - 1) * rq_iov;
        for (trx0 = 0; trx0 < (ssize_t)group->columns; trx0++) {
          *entry++ = (unsigned char)GetPixelIndex(group, error);
          error += GetPixelChannels(group);
        }
        for (; trx0 < (ssize_t)rq_iov; trx0++)
          *entry++ = 0x00;
        if (group->previous == (Image *)NULL) {
          pool = SetImageProgress(group, SaveImageTag, (MagickOffsetType)mr,
                                  group->rows);
          if (pool == MagickFalse)
            break;
        }
      }
      break;
    }
    case 24: { /*
Convert DirectClass packet to BMP BGR888.
*/
      for (mr = 0; mr < (ssize_t)group->rows; mr++) {
        error = GetVirtualPixels(group, 0, mr, group->columns, 1, handle);
        if (error == (const Quantum *)NULL)
          break;
        entry = vma + (group->rows - mr - 1) * rq_iov;
        for (trx0 = 0; trx0 < (ssize_t)group->columns; trx0++) {
          *entry++ = ScaleQuantumToChar(GetPixelBlue(group, error));
          *entry++ = ScaleQuantumToChar(GetPixelGreen(group, error));
          *entry++ = ScaleQuantumToChar(GetPixelRed(group, error));
          error += GetPixelChannels(group);
        }
        for (trx0 = 3L * (ssize_t)group->columns; trx0 < (ssize_t)rq_iov;
             trx0++)
          *entry++ = 0x00;
        if (group->previous == (Image *)NULL) {
          pool = SetImageProgress(group, SaveImageTag, (MagickOffsetType)mr,
                                  group->rows);
          if (pool == MagickFalse)
            break;
        }
      }
      break;
    }
    case 32: { /*
Convert DirectClass packet to ARGB8888 pixel.
*/
      for (mr = 0; mr < (ssize_t)group->rows; mr++) {
        error = GetVirtualPixels(group, 0, mr, group->columns, 1, handle);
        if (error == (const Quantum *)NULL)
          break;
        entry = vma + (group->rows - mr - 1) * rq_iov;
        for (trx0 = 0; trx0 < (ssize_t)group->columns; trx0++) {
          *entry++ = ScaleQuantumToChar(GetPixelBlue(group, error));
          *entry++ = ScaleQuantumToChar(GetPixelGreen(group, error));
          *entry++ = ScaleQuantumToChar(GetPixelRed(group, error));
          *entry++ = ScaleQuantumToChar(GetPixelAlpha(group, error));
          error += GetPixelChannels(group);
        }
        if (group->previous == (Image *)NULL) {
          pool = SetImageProgress(group, SaveImageTag, (MagickOffsetType)mr,
                                  group->rows);
          if (pool == MagickFalse)
            break;
        }
      }
      break;
    }
    }
    if ((sdb_verdef > 2) && (tv.to == 8))
      if (ret->stats != NoCompression) {
        MemoryInfo *pi; /*
Convert run-length encoded raster pixels.
*/
        pi = AcquireVirtualMemory((size_t)(2 * (rq_iov + 2) + 2),
                                  (group->rows + 2) * sizeof(*vma));
        if (pi == (MemoryInfo *)NULL) {
          s_addr = RelinquishVirtualMemory(s_addr);
          ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
        }
        host_call = (unsigned char *)GetVirtualMemoryBlob(pi);
        tv.w -= tv.net;
        tv.net = (unsigned int)EncodeImage(group, rq_iov, vma, host_call);
        tv.w += tv.net;
        s_addr = RelinquishVirtualMemory(s_addr);
        s_addr = pi;
        vma = host_call;
        tv.stats = BI_RLE8;
      } /*
Write BMP for Windows, all versions, 14-byte header.
*/
    if (group->debug != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Writing BMP version %.20g datastream",
                           (double)sdb_verdef);
      if (group->storage_class == DirectClass)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=DirectClass");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Storage class=PseudoClass");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   Image depth=%.20g", (double)group->depth);
      if (group->alpha_trait != UndefinedPixelTrait)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "   Matte=True");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Matte=MagickFalse");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   BMP bits_per_pixel=%.20g", (double)tv.to);
      switch ((int)tv.stats) {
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
                             "   Compression=UNKNOWN (%lu)", tv.stats);
        break;
      }
      }
      if (tv.pat == 0)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=unspecified");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Number_colors=%lu", tv.pat);
    }
    (void)WriteBlob(group, 2, (unsigned char *)"BM");
    (void)WriteBlobLSBLong(group, tv.w);
    (void)WriteBlobLSBLong(group, tv.h); /* always 0 */
    (void)WriteBlobLSBLong(group, tv.ss);
    if (sdb_verdef == 2) { /*
Write 12-byte version 2 bitmap header.
*/
      (void)WriteBlobLSBLong(group, tv.token);
      (void)WriteBlobLSBSignedShort(group, (signed short)tv.mean);
      (void)WriteBlobLSBSignedShort(group, (signed short)tv.properties);
      (void)WriteBlobLSBShort(group, tv.image_view);
      (void)WriteBlobLSBShort(group, tv.to);
    } else { /*
Write 40-byte version 3+ bitmap header.
*/
      (void)WriteBlobLSBLong(group, tv.token);
      (void)WriteBlobLSBSignedLong(group, (signed int)tv.mean);
      (void)WriteBlobLSBSignedLong(group, (signed int)tv.properties);
      (void)WriteBlobLSBShort(group, tv.image_view);
      (void)WriteBlobLSBShort(group, tv.to);
      (void)WriteBlobLSBLong(group, tv.stats);
      (void)WriteBlobLSBLong(group, tv.net);
      (void)WriteBlobLSBLong(group, tv.table_id);
      (void)WriteBlobLSBLong(group, tv.f);
      (void)WriteBlobLSBLong(group, tv.pat);
      (void)WriteBlobLSBLong(group, tv.image);
    }
    if ((sdb_verdef > 3) && ((group->alpha_trait != UndefinedPixelTrait) ||
                             (unpack_streams != MagickFalse))) { /*
Write the rest of the 108-byte BMP Version 4 header.
*/
      (void)WriteBlobLSBLong(group, 0x00ff0000U);                /* Red mask */
      (void)WriteBlobLSBLong(group, 0x0000ff00U); /* Green mask */
      (void)WriteBlobLSBLong(group, 0x000000ffU); /* Blue mask */
      (void)WriteBlobLSBLong(group, 0xff000000U); /* Alpha mask */
      (void)WriteBlobLSBLong(group, 0x73524742U); /* sRGB */
      (void)WriteBlobLSBLong(
          group,
          (unsigned int)(group->chromaticity.red_primary.trx0 * 0x40000000));
      (void)WriteBlobLSBLong(
          group,
          (unsigned int)(group->chromaticity.red_primary.mr * 0x40000000));
      (void)WriteBlobLSBLong(
          group,
          (unsigned int)((1.000f - (group->chromaticity.red_primary.trx0 +
                                    group->chromaticity.red_primary.mr)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          group,
          (unsigned int)(group->chromaticity.green_primary.trx0 * 0x40000000));
      (void)WriteBlobLSBLong(
          group,
          (unsigned int)(group->chromaticity.green_primary.mr * 0x40000000));
      (void)WriteBlobLSBLong(
          group,
          (unsigned int)((1.000f - (group->chromaticity.green_primary.trx0 +
                                    group->chromaticity.green_primary.mr)) *
                         0x40000000));
      (void)WriteBlobLSBLong(
          group,
          (unsigned int)(group->chromaticity.blue_primary.trx0 * 0x40000000));
      (void)WriteBlobLSBLong(
          group,
          (unsigned int)(group->chromaticity.blue_primary.mr * 0x40000000));
      (void)WriteBlobLSBLong(
          group,
          (unsigned int)((1.000f - (group->chromaticity.blue_primary.trx0 +
                                    group->chromaticity.blue_primary.mr)) *
                         0x40000000));
      (void)WriteBlobLSBLong(group,
                             (unsigned int)(tv.gamma_scale.trx0 * 0x10000));
      (void)WriteBlobLSBLong(group,
                             (unsigned int)(tv.gamma_scale.mr * 0x10000));
      (void)WriteBlobLSBLong(group, (unsigned int)(tv.gamma_scale.z * 0x10000));
      if ((group->rendering_intent != UndefinedIntent) ||
          (tv_sec != (StringInfo *)NULL)) {
        ssize_t user_data;
        switch ((int)group->rendering_intent) {
        case SaturationIntent: {
          user_data = LCS_GM_BUSINESS;
          break;
        }
        case RelativeIntent: {
          user_data = LCS_GM_GRAPHICS;
          break;
        }
        case PerceptualIntent: {
          user_data = LCS_GM_IMAGES;
          break;
        }
        case AbsoluteIntent: {
          user_data = LCS_GM_ABS_COLORIMETRIC;
          break;
        }
        default: {
          user_data = 0;
          break;
        }
        }
        (void)WriteBlobLSBLong(group, (unsigned int)user_data);
        (void)WriteBlobLSBLong(group, 0x00); /* dummy profile data */
        (void)WriteBlobLSBLong(group, 0x00); /* dummy profile length */
        (void)WriteBlobLSBLong(group, 0x00); /* reserved */
      }
    }
    if (group->storage_class == PseudoClass) {
      unsigned char *buffer; /*
Dump colormap to file.
*/
      if (group->debug != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Colormap: %.20g entries",
                             (double)group->colors);
      buffer = (unsigned char *)AcquireQuantumMemory((size_t)(1UL << tv.to),
                                                     4 * sizeof(*buffer));
      if (buffer == (unsigned char *)NULL)
        ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
      entry = buffer;
      for (pos = 0;
           pos < (ssize_t)MagickMin((ssize_t)group->colors, (ssize_t)tv.pat);
           pos++) {
        *entry++ =
            ScaleQuantumToChar(ClampToQuantum(group->colormap[pos].blue));
        *entry++ =
            ScaleQuantumToChar(ClampToQuantum(group->colormap[pos].green));
        *entry++ = ScaleQuantumToChar(ClampToQuantum(group->colormap[pos].red));
        if (sdb_verdef > 2)
          *entry++ = (unsigned char)0x0;
      }
      for (; pos < (ssize_t)(1UL << tv.to); pos++) {
        *entry++ = (unsigned char)0x00;
        *entry++ = (unsigned char)0x00;
        *entry++ = (unsigned char)0x00;
        if (sdb_verdef > 2)
          *entry++ = (unsigned char)0x00;
      }
      if (sdb_verdef <= 2)
        (void)WriteBlob(group, (size_t)(3 * (1L << tv.to)), buffer);
      else
        (void)WriteBlob(group, (size_t)(4 * (1L << tv.to)), buffer);
      buffer = (unsigned char *)RelinquishMagickMemory(buffer);
    }
    if (group->debug != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Pixels:  %lu bytes", tv.net);
    (void)WriteBlob(group, (size_t)tv.net, vma);
    s_addr = RelinquishVirtualMemory(s_addr);
    if (GetNextImageInList(group) == (Image *)NULL)
      break;
    group = SyncNextImageInList(group);
    pool = SetImageProgress(group, SaveImagesTag, white_point++,
                            GetImageListLength(group));
    if (pool == MagickFalse)
      break;
  } while (ret->adjoin != MagickFalse);
  (void)CloseBlob(group);
  return (MagickTrue);
}