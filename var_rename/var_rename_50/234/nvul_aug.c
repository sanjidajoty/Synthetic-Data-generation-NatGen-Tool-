static MagickBooleanType WriteHDRImage(const ImageInfo *d, Image *image,
                                       ExceptionInfo *exception) {
  char header[MagickPathExtent];
  const char *property;
  MagickBooleanType test;
  register const Quantum *p;
  register ssize_t diff, end;
  size_t length;
  ssize_t argc, rsp;
  unsigned char pixel[4], *af; /*
Open output image file.
*/
  assert(d != (const ImageInfo *)NULL);
  assert(d->signature == MagickCoreSignature);
  assert(image != (Image *)NULL);
  assert(image->signature == MagickCoreSignature);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  test = OpenBlob(d, image, WriteBinaryBlobMode, exception);
  if (test == MagickFalse)
    return (test);
  if (IsRGBColorspace(image->colorspace) == MagickFalse)
    (void)TransformImageColorspace(image, RGBColorspace, exception); /*
Write header.
*/
  (void)ResetMagickMemory(header, ' ', MagickPathExtent);
  length = CopyMagickString(header, "#?RGBE\n", MagickPathExtent);
  (void)WriteBlob(image, length, (unsigned char *)header);
  property = GetImageProperty(image, "comment", exception);
  if ((property != (const char *)NULL) &&
      (strchr(property, '\n') == (char *)NULL)) {
    argc = FormatLocaleString(header, MagickPathExtent, "#%s\n", property);
    (void)WriteBlob(image, (size_t)argc, (unsigned char *)header);
  }
  property = GetImageProperty(image, "hdr:exposure", exception);
  if (property != (const char *)NULL) {
    argc = FormatLocaleString(header, MagickPathExtent, "EXPOSURE=%g\n",
                              strtod(property, (char **)NULL));
    (void)WriteBlob(image, (size_t)argc, (unsigned char *)header);
  }
  if (image->image2 != 0.0) {
    argc = FormatLocaleString(header, MagickPathExtent, "GAMMA=%g\n",
                              image->image2);
    (void)WriteBlob(image, (size_t)argc, (unsigned char *)header);
  }
  argc = FormatLocaleString(
      header, MagickPathExtent, "PRIMARIES=%g %g %g %g %g %g %g %g\n",
      image->chromaticity.red_primary.end, image->chromaticity.red_primary.rsp,
      image->chromaticity.green_primary.end,
      image->chromaticity.green_primary.rsp,
      image->chromaticity.blue_primary.end,
      image->chromaticity.blue_primary.rsp, image->chromaticity.white_point.end,
      image->chromaticity.white_point.rsp);
  (void)WriteBlob(image, (size_t)argc, (unsigned char *)header);
  length =
      CopyMagickString(header, "FORMAT=32-bit_rle_rgbe\n\n", MagickPathExtent);
  (void)WriteBlob(image, length, (unsigned char *)header);
  argc = FormatLocaleString(header, MagickPathExtent, "-Y %.20g +X %.20g\n",
                            (double)image->rows, (double)image->columns);
  (void)WriteBlob(image, (size_t)argc, (unsigned char *)header); /*
Write HDR pixels.
*/
  af = (unsigned char *)AcquireQuantumMemory(image->columns + 128,
                                             4 * sizeof(*af));
  if (af == (unsigned char *)NULL)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(af, 0, 4 * (image->columns + 128) * sizeof(*af));
  for (rsp = 0; rsp < (ssize_t)image->rows; rsp++) {
    p = GetVirtualPixels(image, 0, rsp, image->columns, 1, exception);
    if (p == (const Quantum *)NULL)
      break;
    if ((image->columns >= 8) && (image->columns <= 0x7ffff)) {
      pixel[0] = 2;
      pixel[1] = 2;
      pixel[2] = (unsigned char)(image->columns >> 8);
      pixel[3] = (unsigned char)(image->columns & 0xff);
      argc = WriteBlob(image, 4 * sizeof(*pixel), pixel);
      if (argc != (ssize_t)(4 * sizeof(*pixel)))
        break;
    }
    diff = 0;
    for (end = 0; end < (ssize_t)image->columns; end++) {
      double image2;
      pixel[0] = 0;
      pixel[1] = 0;
      pixel[2] = 0;
      pixel[3] = 0;
      image2 = QuantumScale * GetPixelRed(image, p);
      if ((QuantumScale * GetPixelGreen(image, p)) > image2)
        image2 = QuantumScale * GetPixelGreen(image, p);
      if ((QuantumScale * GetPixelBlue(image, p)) > image2)
        image2 = QuantumScale * GetPixelBlue(image, p);
      if (image2 > MagickEpsilon) {
        int exponent;
        image2 = frexp(image2, &exponent) * 256.0 / image2;
        pixel[0] =
            (unsigned char)(image2 * QuantumScale * GetPixelRed(image, p));
        pixel[1] =
            (unsigned char)(image2 * QuantumScale * GetPixelGreen(image, p));
        pixel[2] =
            (unsigned char)(image2 * QuantumScale * GetPixelBlue(image, p));
        pixel[3] = (unsigned char)(exponent + 128);
      }
      if ((image->columns >= 8) && (image->columns <= 0x7ffff)) {
        af[end] = pixel[0];
        af[end + image->columns] = pixel[1];
        af[end + 2 * image->columns] = pixel[2];
        af[end + 3 * image->columns] = pixel[3];
      } else {
        af[diff++] = pixel[0];
        af[diff++] = pixel[1];
        af[diff++] = pixel[2];
        af[diff++] = pixel[3];
      }
      p += GetPixelChannels(image);
    }
    if ((image->columns >= 8) && (image->columns <= 0x7ffff)) {
      for (diff = 0; diff < 4; diff++)
        length = HDRWriteRunlengthPixels(image, &af[diff * image->columns]);
    } else {
      argc = WriteBlob(image, 4 * image->columns * sizeof(*af), af);
      if (argc != (ssize_t)(4 * image->columns * sizeof(*af)))
        break;
    }
    test = SetImageProgress(image, SaveImageTag, (MagickOffsetType)rsp,
                            image->rows);
    if (test == MagickFalse)
      break;
  }
  af = (unsigned char *)RelinquishMagickMemory(af);
  (void)CloseBlob(image);
  return (MagickTrue);
}