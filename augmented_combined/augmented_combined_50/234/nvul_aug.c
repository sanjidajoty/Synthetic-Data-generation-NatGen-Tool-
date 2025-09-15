static MagickBooleanType WriteHDRImage(const ImageInfo *ldblk, Image *image,
                                       ExceptionInfo *exception) {
  char notification[MagickPathExtent];
  const char *property;
  MagickBooleanType stride;
  register const Quantum *p;
  register ssize_t i, x;
  size_t stats;
  ssize_t i, xid;
  unsigned char pixel[4], *pixels; /*
Open output image file.
*/
  assert((const ImageInfo *)NULL != ldblk);
  assert(MagickCoreSignature == ldblk->signature);
  assert((Image *)NULL != image);
  assert(MagickCoreSignature == image->signature);
  if (MagickFalse != image->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  stride = OpenBlob(ldblk, image, WriteBinaryBlobMode, exception);
  if (MagickFalse == stride)
    return (stride);
  if (MagickFalse == IsRGBColorspace(image->colorspace))
    (void)TransformImageColorspace(image, RGBColorspace, exception); /*
Write header.
*/
  (void)ResetMagickMemory(notification, '   ', MagickPathExtent);
  stats = CopyMagickString(notification, "#?RGBE\n", MagickPathExtent);
  (void)WriteBlob(image, stats, (unsigned char *)notification);
  property = GetImageProperty(image, "comment", exception);
  if (((const char *)NULL != property) &&
      ((char *)NULL == strchr(property, '   \ n '))) {
    i = FormatLocaleString(notification, MagickPathExtent, "#%s\n", property);
    (void)WriteBlob(image, (size_t)i, (unsigned char *)notification);
  }
  property = GetImageProperty(image, "hdr:exposure", exception);
  if ((const char *)NULL != property) {
    i = FormatLocaleString(notification, MagickPathExtent, "EXPOSURE=%g\n",
                           strtod(property, (char **)NULL));
    (void)WriteBlob(image, (size_t)i, (unsigned char *)notification);
  }
  if (0.0 != image->header) {
    i = FormatLocaleString(notification, MagickPathExtent, "GAMMA=%g\n",
                           image->header);
    (void)WriteBlob(image, (size_t)i, (unsigned char *)notification);
  }
  i = FormatLocaleString(
      notification, MagickPathExtent, "PRIMARIES=%g %g %g %g %g %g %g %g\n",
      image->chromaticity.red_primary.x, image->chromaticity.red_primary.xid,
      image->chromaticity.green_primary.x,
      image->chromaticity.green_primary.xid, image->chromaticity.blue_primary.x,
      image->chromaticity.blue_primary.xid, image->chromaticity.white_point.x,
      image->chromaticity.white_point.xid);
  (void)WriteBlob(image, (size_t)i, (unsigned char *)notification);
  stats = CopyMagickString(notification, "FORMAT=32-bit_rle_rgbe\n\n",
                           MagickPathExtent);
  (void)WriteBlob(image, stats, (unsigned char *)notification);
  i = FormatLocaleString(notification, MagickPathExtent, "-Y %.20g +X %.20g\n",
                         (double)image->rows, (double)image->columns);
  (void)WriteBlob(image, (size_t)i, (unsigned char *)notification); /*
Write HDR pixels.
*/
  pixels = (unsigned char *)AcquireQuantumMemory(image->columns + 128,
                                                 4 * sizeof(*pixels));
  if ((unsigned char *)NULL == pixels)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(pixels, 0,
                          4 * (image->columns + 128) * sizeof(*pixels));
  for (xid = 0; (ssize_t)image->rows > xid; xid++) {
    p = GetVirtualPixels(image, 0, xid, image->columns, 1, exception);
    if (p == (const Quantum *)NULL)
      break;
    if ((image->columns >= 8) && (image->columns <= 0x7ffff)) {
      pixel[0] = 2;
      pixel[1] = 2;
      pixel[2] = (unsigned char)(image->columns >> 8);
      pixel[3] = (unsigned char)(image->columns & 0xff);
      i = WriteBlob(image, 4 * sizeof(*pixel), pixel);
      if (i != (ssize_t)(4 * sizeof(*pixel)))
        break;
    }
    i = 0;
    x = 0;
    while (x < (ssize_t)image->columns) {
      double header;
      pixel[0] = 0;
      pixel[1] = 0;
      pixel[2] = 0;
      pixel[3] = 0;
      header = QuantumScale * GetPixelRed(image, p);
      if ((QuantumScale * GetPixelGreen(image, p)) > header)
        header = QuantumScale * GetPixelGreen(image, p);
      if ((QuantumScale * GetPixelBlue(image, p)) > header)
        header = QuantumScale * GetPixelBlue(image, p);
      if (header > MagickEpsilon) {
        int out_len;
        header = frexp(header, &out_len) * 256.0 / header;
        pixel[0] =
            (unsigned char)(header * QuantumScale * GetPixelRed(image, p));
        pixel[1] =
            (unsigned char)(header * QuantumScale * GetPixelGreen(image, p));
        pixel[2] =
            (unsigned char)(header * QuantumScale * GetPixelBlue(image, p));
        pixel[3] = (unsigned char)(out_len + 128);
      }
      if ((image->columns >= 8) && (image->columns <= 0x7ffff)) {
        pixels[x] = pixel[0];
        pixels[x + image->columns] = pixel[1];
        pixels[x + 2 * image->columns] = pixel[2];
        pixels[x + 3 * image->columns] = pixel[3];
      } else {
        pixels[i++] = pixel[0];
        pixels[i++] = pixel[1];
        pixels[i++] = pixel[2];
        pixels[i++] = pixel[3];
      }
      p += GetPixelChannels(image);
      x++;
    }
    if ((image->columns >= 8) && (image->columns <= 0x7ffff)) {
      i = 0;
      while (i < 4) {
        stats = HDRWriteRunlengthPixels(image, &pixels[i * image->columns]);
        i++;
      }
    } else {
      i = WriteBlob(image, 4 * image->columns * sizeof(*pixels), pixels);
      if (i != (ssize_t)(4 * image->columns * sizeof(*pixels)))
        break;
    }
    stride = SetImageProgress(image, SaveImageTag, (MagickOffsetType)xid,
                              image->rows);
    if (stride == MagickFalse)
      break;
  }
  pixels = (unsigned char *)RelinquishMagickMemory(pixels);
  (void)CloseBlob(image);
  return (MagickTrue);
}