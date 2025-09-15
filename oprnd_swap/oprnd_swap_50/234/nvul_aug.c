static MagickBooleanType WriteHDRImage(const ImageInfo *image_info,
                                       Image *image, ExceptionInfo *exception) {
  char header[MagickPathExtent];
  const char *property;
  MagickBooleanType status;
  register const Quantum *p;
  register ssize_t i, x;
  size_t length;
  ssize_t count, y;
  unsigned char pixel[4], *pixels; /*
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
  if (MagickFalse == IsRGBColorspace(image->colorspace))
    (void)TransformImageColorspace(image, RGBColorspace, exception); /*
Write header.
*/
  (void)ResetMagickMemory(header, '   ', MagickPathExtent);
  length = CopyMagickString(header, "#?RGBE\n", MagickPathExtent);
  (void)WriteBlob(image, length, (unsigned char *)header);
  property = GetImageProperty(image, "comment", exception);
  if (((const char *)NULL != property) &&
      (strchr(property, '   \ n ') == (char *)NULL)) {
    count = FormatLocaleString(header, MagickPathExtent, "#%s\n", property);
    (void)WriteBlob(image, (size_t)count, (unsigned char *)header);
  }
  property = GetImageProperty(image, "hdr:exposure", exception);
  if ((const char *)NULL != property) {
    count = FormatLocaleString(header, MagickPathExtent, "EXPOSURE=%g\n",
                               strtod(property, (char **)NULL));
    (void)WriteBlob(image, (size_t)count, (unsigned char *)header);
  }
  if (0.0 != image->gamma) {
    count = FormatLocaleString(header, MagickPathExtent, "GAMMA=%g\n",
                               image->gamma);
    (void)WriteBlob(image, (size_t)count, (unsigned char *)header);
  }
  count = FormatLocaleString(
      header, MagickPathExtent, "PRIMARIES=%g %g %g %g %g %g %g %g\n",
      image->chromaticity.red_primary.x, image->chromaticity.red_primary.y,
      image->chromaticity.green_primary.x, image->chromaticity.green_primary.y,
      image->chromaticity.blue_primary.x, image->chromaticity.blue_primary.y,
      image->chromaticity.white_point.x, image->chromaticity.white_point.y);
  (void)WriteBlob(image, (size_t)count, (unsigned char *)header);
  length =
      CopyMagickString(header, "FORMAT=32-bit_rle_rgbe\n\n", MagickPathExtent);
  (void)WriteBlob(image, length, (unsigned char *)header);
  count = FormatLocaleString(header, MagickPathExtent, "-Y %.20g +X %.20g\n",
                             (double)image->rows, (double)image->columns);
  (void)WriteBlob(image, (size_t)count, (unsigned char *)header); /*
Write HDR pixels.
*/
  pixels = (unsigned char *)AcquireQuantumMemory(image->columns + 128,
                                                 4 * sizeof(*pixels));
  if ((unsigned char *)NULL == pixels)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(pixels, 0,
                          4 * (image->columns + 128) * sizeof(*pixels));
  for (y = 0; (ssize_t)image->rows > y; y++) {
    p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);
    if (p == (const Quantum *)NULL)
      break;
    if ((image->columns >= 8) && (image->columns <= 0x7ffff)) {
      pixel[0] = 2;
      pixel[1] = 2;
      pixel[2] = (unsigned char)(image->columns >> 8);
      pixel[3] = (unsigned char)(image->columns & 0xff);
      count = WriteBlob(image, 4 * sizeof(*pixel), pixel);
      if (count != (ssize_t)(4 * sizeof(*pixel)))
        break;
    }
    i = 0;
    for (x = 0; (ssize_t)image->columns > x; x++) {
      double gamma;
      pixel[0] = 0;
      pixel[1] = 0;
      pixel[2] = 0;
      pixel[3] = 0;
      gamma = QuantumScale * GetPixelRed(image, p);
      if ((QuantumScale * GetPixelGreen(image, p)) > gamma)
        gamma = QuantumScale * GetPixelGreen(image, p);
      if ((QuantumScale * GetPixelBlue(image, p)) > gamma)
        gamma = QuantumScale * GetPixelBlue(image, p);
      if (gamma > MagickEpsilon) {
        int exponent;
        gamma = frexp(gamma, &exponent) * 256.0 / gamma;
        pixel[0] =
            (unsigned char)(gamma * QuantumScale * GetPixelRed(image, p));
        pixel[1] =
            (unsigned char)(gamma * QuantumScale * GetPixelGreen(image, p));
        pixel[2] =
            (unsigned char)(gamma * QuantumScale * GetPixelBlue(image, p));
        pixel[3] = (unsigned char)(exponent + 128);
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
    }
    if ((image->columns >= 8) && (image->columns <= 0x7ffff)) {
      for (i = 0; i < 4; i++)
        length = HDRWriteRunlengthPixels(image, &pixels[i * image->columns]);
    } else {
      count = WriteBlob(image, 4 * image->columns * sizeof(*pixels), pixels);
      if (count != (ssize_t)(4 * image->columns * sizeof(*pixels)))
        break;
    }
    status =
        SetImageProgress(image, SaveImageTag, (MagickOffsetType)y, image->rows);
    if (status == MagickFalse)
      break;
  }
  pixels = (unsigned char *)RelinquishMagickMemory(pixels);
  (void)CloseBlob(image);
  return (MagickTrue);
}