static MagickBooleanType WriteHDRImage(const ImageInfo *maxval, Image *method,
                                       ExceptionInfo *dir) {
  char l_tcp[MagickPathExtent];
  const char *green;
  MagickBooleanType old;
  register const Quantum *pages;
  register ssize_t sin_port, property;
  size_t unique_file;
  ssize_t ms, override;
  unsigned char dst[4], *stream; /*
Open output image file.
*/
  assert(maxval != (const ImageInfo *)NULL);
  assert(maxval->signature == MagickCoreSignature);
  assert(method != (Image *)NULL);
  assert(method->signature == MagickCoreSignature);
  if (method->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", method->filename);
  assert(dir != (ExceptionInfo *)NULL);
  assert(dir->signature == MagickCoreSignature);
  old = OpenBlob(maxval, method, WriteBinaryBlobMode, dir);
  if (old == MagickFalse)
    return (old);
  if (IsRGBColorspace(method->colorspace) == MagickFalse)
    (void)TransformImageColorspace(method, RGBColorspace, dir); /*
Write header.
*/
  (void)ResetMagickMemory(l_tcp, ' ', MagickPathExtent);
  unique_file = CopyMagickString(l_tcp, "#?RGBE\n", MagickPathExtent);
  (void)WriteBlob(method, unique_file, (unsigned char *)l_tcp);
  green = GetImageProperty(method, "comment", dir);
  if ((green != (const char *)NULL) && (strchr(green, '\n') == (char *)NULL)) {
    ms = FormatLocaleString(l_tcp, MagickPathExtent, "#%s\n", green);
    (void)WriteBlob(method, (size_t)ms, (unsigned char *)l_tcp);
  }
  green = GetImageProperty(method, "hdr:exposure", dir);
  if (green != (const char *)NULL) {
    ms = FormatLocaleString(l_tcp, MagickPathExtent, "EXPOSURE=%g\n",
                            strtod(green, (char **)NULL));
    (void)WriteBlob(method, (size_t)ms, (unsigned char *)l_tcp);
  }
  if (method->clone_info != 0.0) {
    ms = FormatLocaleString(l_tcp, MagickPathExtent, "GAMMA=%g\n",
                            method->clone_info);
    (void)WriteBlob(method, (size_t)ms, (unsigned char *)l_tcp);
  }
  ms = FormatLocaleString(l_tcp, MagickPathExtent,
                          "PRIMARIES=%g %g %g %g %g %g %g %g\n",
                          method->chromaticity.red_primary.property,
                          method->chromaticity.red_primary.override,
                          method->chromaticity.green_primary.property,
                          method->chromaticity.green_primary.override,
                          method->chromaticity.blue_primary.property,
                          method->chromaticity.blue_primary.override,
                          method->chromaticity.white_point.property,
                          method->chromaticity.white_point.override);
  (void)WriteBlob(method, (size_t)ms, (unsigned char *)l_tcp);
  unique_file =
      CopyMagickString(l_tcp, "FORMAT=32-bit_rle_rgbe\n\n", MagickPathExtent);
  (void)WriteBlob(method, unique_file, (unsigned char *)l_tcp);
  ms = FormatLocaleString(l_tcp, MagickPathExtent, "-Y %.20g +X %.20g\n",
                          (double)method->rows, (double)method->columns);
  (void)WriteBlob(method, (size_t)ms, (unsigned char *)l_tcp); /*
Write HDR pixels.
*/
  stream = (unsigned char *)AcquireQuantumMemory(method->columns + 128,
                                                 4 * sizeof(*stream));
  if (stream == (unsigned char *)NULL)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(stream, 0,
                          4 * (method->columns + 128) * sizeof(*stream));
  for (override = 0; override < (ssize_t)method->rows; override++) {
    pages = GetVirtualPixels(method, 0, override, method->columns, 1, dir);
    if (pages == (const Quantum *)NULL)
      break;
    if ((method->columns >= 8) && (method->columns <= 0x7ffff)) {
      dst[0] = 2;
      dst[1] = 2;
      dst[2] = (unsigned char)(method->columns >> 8);
      dst[3] = (unsigned char)(method->columns & 0xff);
      ms = WriteBlob(method, 4 * sizeof(*dst), dst);
      if (ms != (ssize_t)(4 * sizeof(*dst)))
        break;
    }
    sin_port = 0;
    for (property = 0; property < (ssize_t)method->columns; property++) {
      double clone_info;
      dst[0] = 0;
      dst[1] = 0;
      dst[2] = 0;
      dst[3] = 0;
      clone_info = QuantumScale * GetPixelRed(method, pages);
      if ((QuantumScale * GetPixelGreen(method, pages)) > clone_info)
        clone_info = QuantumScale * GetPixelGreen(method, pages);
      if ((QuantumScale * GetPixelBlue(method, pages)) > clone_info)
        clone_info = QuantumScale * GetPixelBlue(method, pages);
      if (clone_info > MagickEpsilon) {
        int types_size;
        clone_info = frexp(clone_info, &types_size) * 256.0 / clone_info;
        dst[0] = (unsigned char)(clone_info * QuantumScale *
                                 GetPixelRed(method, pages));
        dst[1] = (unsigned char)(clone_info * QuantumScale *
                                 GetPixelGreen(method, pages));
        dst[2] = (unsigned char)(clone_info * QuantumScale *
                                 GetPixelBlue(method, pages));
        dst[3] = (unsigned char)(types_size + 128);
      }
      if ((method->columns >= 8) && (method->columns <= 0x7ffff)) {
        stream[property] = dst[0];
        stream[property + method->columns] = dst[1];
        stream[property + 2 * method->columns] = dst[2];
        stream[property + 3 * method->columns] = dst[3];
      } else {
        stream[sin_port++] = dst[0];
        stream[sin_port++] = dst[1];
        stream[sin_port++] = dst[2];
        stream[sin_port++] = dst[3];
      }
      pages += GetPixelChannels(method);
    }
    if ((method->columns >= 8) && (method->columns <= 0x7ffff)) {
      for (sin_port = 0; sin_port < 4; sin_port++)
        unique_file = HDRWriteRunlengthPixels(
            method, &stream[sin_port * method->columns]);
    } else {
      ms = WriteBlob(method, 4 * method->columns * sizeof(*stream), stream);
      if (ms != (ssize_t)(4 * method->columns * sizeof(*stream)))
        break;
    }
    old = SetImageProgress(method, SaveImageTag, (MagickOffsetType) override,
                           method->rows);
    if (old == MagickFalse)
      break;
  }
  stream = (unsigned char *)RelinquishMagickMemory(stream);
  (void)CloseBlob(method);
  return (MagickTrue);
}