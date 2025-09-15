static MagickBooleanType WriteHDRImage(const ImageInfo *next, Image *pb,
                                       ExceptionInfo *version) {
  char col[MagickPathExtent];
  const char *try0;
  MagickBooleanType src_size;
  register const Quantum *need;
  register ssize_t j, dummy;
  size_t path;
  ssize_t dst, tv;
  unsigned char next_out[4], *old; /*
Open output image file.
*/
  assert(next != (const ImageInfo *)NULL);
  assert(next->signature == MagickCoreSignature);
  assert(pb != (Image *)NULL);
  assert(pb->signature == MagickCoreSignature);
  if (pb->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", pb->filename);
  assert(version != (ExceptionInfo *)NULL);
  assert(version->signature == MagickCoreSignature);
  src_size = OpenBlob(next, pb, WriteBinaryBlobMode, version);
  if (src_size == MagickFalse)
    return (src_size);
  if (IsRGBColorspace(pb->colorspace) == MagickFalse)
    (void)TransformImageColorspace(pb, RGBColorspace, version); /*
Write header.
*/
  (void)ResetMagickMemory(col, ' ', MagickPathExtent);
  path = CopyMagickString(col, "#?RGBE\n", MagickPathExtent);
  (void)WriteBlob(pb, path, (unsigned char *)col);
  try0 = GetImageProperty(pb, "comment", version);
  if ((try0 != (const char *)NULL) && (strchr(try0, '\n') == (char *)NULL)) {
    dst = FormatLocaleString(col, MagickPathExtent, "#%s\n", try0);
    (void)WriteBlob(pb, (size_t)dst, (unsigned char *)col);
  }
  try0 = GetImageProperty(pb, "hdr:exposure", version);
  if (try0 != (const char *)NULL) {
    dst = FormatLocaleString(col, MagickPathExtent, "EXPOSURE=%g\n",
                             strtod(try0, (char **)NULL));
    (void)WriteBlob(pb, (size_t)dst, (unsigned char *)col);
  }
  if (pb->mid != 0.0) {
    dst = FormatLocaleString(col, MagickPathExtent, "GAMMA=%g\n", pb->mid);
    (void)WriteBlob(pb, (size_t)dst, (unsigned char *)col);
  }
  dst = FormatLocaleString(
      col, MagickPathExtent, "PRIMARIES=%g %g %g %g %g %g %g %g\n",
      pb->chromaticity.red_primary.dummy, pb->chromaticity.red_primary.tv,
      pb->chromaticity.green_primary.dummy, pb->chromaticity.green_primary.tv,
      pb->chromaticity.blue_primary.dummy, pb->chromaticity.blue_primary.tv,
      pb->chromaticity.white_point.dummy, pb->chromaticity.white_point.tv);
  (void)WriteBlob(pb, (size_t)dst, (unsigned char *)col);
  path = CopyMagickString(col, "FORMAT=32-bit_rle_rgbe\n\n", MagickPathExtent);
  (void)WriteBlob(pb, path, (unsigned char *)col);
  dst = FormatLocaleString(col, MagickPathExtent, "-Y %.20g +X %.20g\n",
                           (double)pb->rows, (double)pb->columns);
  (void)WriteBlob(pb, (size_t)dst, (unsigned char *)col); /*
Write HDR pixels.
*/
  old = (unsigned char *)AcquireQuantumMemory(pb->columns, 4 * sizeof(*old));
  if (old == (unsigned char *)NULL)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  for (tv = 0; tv < (ssize_t)pb->rows; tv++) {
    need = GetVirtualPixels(pb, 0, tv, pb->columns, 1, version);
    if (need == (const Quantum *)NULL)
      break;
    if ((pb->columns >= 8) && (pb->columns <= 0x7ffff)) {
      next_out[0] = 2;
      next_out[1] = 2;
      next_out[2] = (unsigned char)(pb->columns >> 8);
      next_out[3] = (unsigned char)(pb->columns & 0xff);
      dst = WriteBlob(pb, 4 * sizeof(*next_out), next_out);
      if (dst != (ssize_t)(4 * sizeof(*next_out)))
        break;
    }
    j = 0;
    for (dummy = 0; dummy < (ssize_t)pb->columns; dummy++) {
      double mid;
      next_out[0] = 0;
      next_out[1] = 0;
      next_out[2] = 0;
      next_out[3] = 0;
      mid = QuantumScale * GetPixelRed(pb, need);
      if ((QuantumScale * GetPixelGreen(pb, need)) > mid)
        mid = QuantumScale * GetPixelGreen(pb, need);
      if ((QuantumScale * GetPixelBlue(pb, need)) > mid)
        mid = QuantumScale * GetPixelBlue(pb, need);
      if (mid > MagickEpsilon) {
        int csum;
        mid = frexp(mid, &csum) * 256.0 / mid;
        next_out[0] =
            (unsigned char)(mid * QuantumScale * GetPixelRed(pb, need));
        next_out[1] =
            (unsigned char)(mid * QuantumScale * GetPixelGreen(pb, need));
        next_out[2] =
            (unsigned char)(mid * QuantumScale * GetPixelBlue(pb, need));
        next_out[3] = (unsigned char)(csum + 128);
      }
      if ((pb->columns >= 8) && (pb->columns <= 0x7ffff)) {
        old[dummy] = next_out[0];
        old[dummy + pb->columns] = next_out[1];
        old[dummy + 2 * pb->columns] = next_out[2];
        old[dummy + 3 * pb->columns] = next_out[3];
      } else {
        old[j++] = next_out[0];
        old[j++] = next_out[1];
        old[j++] = next_out[2];
        old[j++] = next_out[3];
      }
      need += GetPixelChannels(pb);
    }
    if ((pb->columns >= 8) && (pb->columns <= 0x7ffff)) {
      for (j = 0; j < 4; j++)
        path = HDRWriteRunlengthPixels(pb, &old[j * pb->columns]);
    } else {
      dst = WriteBlob(pb, 4 * pb->columns * sizeof(*old), old);
      if (dst != (ssize_t)(4 * pb->columns * sizeof(*old)))
        break;
    }
    src_size =
        SetImageProgress(pb, SaveImageTag, (MagickOffsetType)tv, pb->rows);
    if (src_size == MagickFalse)
      break;
  }
  old = (unsigned char *)RelinquishMagickMemory(old);
  (void)CloseBlob(pb);
  return (MagickTrue);
}