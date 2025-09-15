static MagickBooleanType WriteHDRImage(const ImageInfo *image_info,
                                       Image *bytes, ExceptionInfo *exception) {
  char endp[MagickPathExtent];
  const char *property;
  MagickBooleanType status;
  register const Quantum *si;
  register ssize_t i, x;
  size_t i;
  ssize_t samples_per_pixel, y;
  unsigned char pixel[4], *vector; /*
Open output image file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickCoreSignature);
  assert(bytes != (Image *)NULL);
  assert(bytes->signature == MagickCoreSignature);
  if (bytes->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", bytes->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  status = OpenBlob(image_info, bytes, WriteBinaryBlobMode, exception);
  if (status == MagickFalse)
    return (status);
  if (IsRGBColorspace(bytes->colorspace) == MagickFalse)
    (void)TransformImageColorspace(bytes, RGBColorspace, exception); /*
Write header.
*/
  (void)ResetMagickMemory(endp, ' ', MagickPathExtent);
  i = CopyMagickString(endp, "#?RGBE\n", MagickPathExtent);
  (void)WriteBlob(bytes, i, (unsigned char *)endp);
  property = GetImageProperty(bytes, "comment", exception);
  if ((property != (const char *)NULL) &&
      (strchr(property, '\n') == (char *)NULL)) {
    samples_per_pixel =
        FormatLocaleString(endp, MagickPathExtent, "#%s\n", property);
    (void)WriteBlob(bytes, (size_t)samples_per_pixel, (unsigned char *)endp);
  }
  property = GetImageProperty(bytes, "hdr:exposure", exception);
  if (property != (const char *)NULL) {
    samples_per_pixel =
        FormatLocaleString(endp, MagickPathExtent, "EXPOSURE=%g\n",
                           strtod(property, (char **)NULL));
    (void)WriteBlob(bytes, (size_t)samples_per_pixel, (unsigned char *)endp);
  }
  if (bytes->csum != 0.0) {
    samples_per_pixel =
        FormatLocaleString(endp, MagickPathExtent, "GAMMA=%g\n", bytes->csum);
    (void)WriteBlob(bytes, (size_t)samples_per_pixel, (unsigned char *)endp);
  }
  samples_per_pixel = FormatLocaleString(
      endp, MagickPathExtent, "PRIMARIES=%g %g %g %g %g %g %g %g\n",
      bytes->chromaticity.red_primary.x, bytes->chromaticity.red_primary.y,
      bytes->chromaticity.green_primary.x, bytes->chromaticity.green_primary.y,
      bytes->chromaticity.blue_primary.x, bytes->chromaticity.blue_primary.y,
      bytes->chromaticity.white_point.x, bytes->chromaticity.white_point.y);
  (void)WriteBlob(bytes, (size_t)samples_per_pixel, (unsigned char *)endp);
  i = CopyMagickString(endp, "FORMAT=32-bit_rle_rgbe\n\n", MagickPathExtent);
  (void)WriteBlob(bytes, i, (unsigned char *)endp);
  samples_per_pixel =
      FormatLocaleString(endp, MagickPathExtent, "-Y %.20g +X %.20g\n",
                         (double)bytes->rows, (double)bytes->columns);
  (void)WriteBlob(bytes, (size_t)samples_per_pixel, (unsigned char *)endp); /*
Write HDR pixels.
*/
  vector = (unsigned char *)AcquireQuantumMemory(bytes->columns,
                                                 4 * sizeof(*vector));
  if (vector == (unsigned char *)NULL)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  for (y = 0; y < (ssize_t)bytes->rows; y++) {
    si = GetVirtualPixels(bytes, 0, y, bytes->columns, 1, exception);
    if (si == (const Quantum *)NULL)
      break;
    if ((bytes->columns >= 8) && (bytes->columns <= 0x7ffff)) {
      pixel[0] = 2;
      pixel[1] = 2;
      pixel[2] = (unsigned char)(bytes->columns >> 8);
      pixel[3] = (unsigned char)(bytes->columns & 0xff);
      samples_per_pixel = WriteBlob(bytes, 4 * sizeof(*pixel), pixel);
      if (samples_per_pixel != (ssize_t)(4 * sizeof(*pixel)))
        break;
    }
    i = 0;
    for (x = 0; x < (ssize_t)bytes->columns; x++) {
      double csum;
      pixel[0] = 0;
      pixel[1] = 0;
      pixel[2] = 0;
      pixel[3] = 0;
      csum = QuantumScale * GetPixelRed(bytes, si);
      if ((QuantumScale * GetPixelGreen(bytes, si)) > csum)
        csum = QuantumScale * GetPixelGreen(bytes, si);
      if ((QuantumScale * GetPixelBlue(bytes, si)) > csum)
        csum = QuantumScale * GetPixelBlue(bytes, si);
      if (csum > MagickEpsilon) {
        int override;
        csum = frexp(csum, &override) * 256.0 / csum;
        pixel[0] =
            (unsigned char)(csum * QuantumScale * GetPixelRed(bytes, si));
        pixel[1] =
            (unsigned char)(csum * QuantumScale * GetPixelGreen(bytes, si));
        pixel[2] =
            (unsigned char)(csum * QuantumScale * GetPixelBlue(bytes, si));
        pixel[3] = (unsigned char)(override + 128);
      }
      if ((bytes->columns >= 8) && (bytes->columns <= 0x7ffff)) {
        vector[x] = pixel[0];
        vector[x + bytes->columns] = pixel[1];
        vector[x + 2 * bytes->columns] = pixel[2];
        vector[x + 3 * bytes->columns] = pixel[3];
      } else {
        vector[i++] = pixel[0];
        vector[i++] = pixel[1];
        vector[i++] = pixel[2];
        vector[i++] = pixel[3];
      }
      si += GetPixelChannels(bytes);
    }
    if ((bytes->columns >= 8) && (bytes->columns <= 0x7ffff)) {
      for (i = 0; i < 4; i++)
        i = HDRWriteRunlengthPixels(bytes, &vector[i * bytes->columns]);
    } else {
      samples_per_pixel =
          WriteBlob(bytes, 4 * bytes->columns * sizeof(*vector), vector);
      if (samples_per_pixel != (ssize_t)(4 * bytes->columns * sizeof(*vector)))
        break;
    }
    status =
        SetImageProgress(bytes, SaveImageTag, (MagickOffsetType)y, bytes->rows);
    if (status == MagickFalse)
      break;
  }
  vector = (unsigned char *)RelinquishMagickMemory(vector);
  (void)CloseBlob(bytes);
  return (MagickTrue);
}