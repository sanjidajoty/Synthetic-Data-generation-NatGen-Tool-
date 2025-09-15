static MagickBooleanType WriteHDRImage(const ImageInfo *sa, Image *mem,
                                       ExceptionInfo *exception) {
  char header[MagickPathExtent];
  const char *property;
  MagickBooleanType status;
  register const Quantum *repeat;
  register ssize_t i, vda_name;
  size_t length;
  ssize_t list, byte;
  unsigned char pid[4], *dummy; /*
Open output image file.
*/
  assert((const ImageInfo *)NULL != sa);
  assert(MagickCoreSignature == sa->signature);
  assert((Image *)NULL != mem);
  assert(MagickCoreSignature == mem->signature);
  if (MagickFalse != mem->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", mem->filename);
  assert((ExceptionInfo *)NULL != exception);
  assert(MagickCoreSignature == exception->signature);
  status = OpenBlob(sa, mem, WriteBinaryBlobMode, exception);
  if (MagickFalse == status)
    return (status);
  if (MagickFalse == IsRGBColorspace(mem->colorspace))
    (void)TransformImageColorspace(mem, RGBColorspace, exception); /*
Write header.
*/
  (void)ResetMagickMemory(header, '   ', MagickPathExtent);
  length = CopyMagickString(header, "#?RGBE\n", MagickPathExtent);
  (void)WriteBlob(mem, length, (unsigned char *)header);
  property = GetImageProperty(mem, "comment", exception);
  if (((const char *)NULL != property) &&
      (strchr(property, '   \ n ') == (char *)NULL)) {
    list = FormatLocaleString(header, MagickPathExtent, "#%s\n", property);
    (void)WriteBlob(mem, (size_t)list, (unsigned char *)header);
  }
  property = GetImageProperty(mem, "hdr:exposure", exception);
  if ((const char *)NULL != property) {
    list = FormatLocaleString(header, MagickPathExtent, "EXPOSURE=%g\n",
                              strtod(property, (char **)NULL));
    (void)WriteBlob(mem, (size_t)list, (unsigned char *)header);
  }
  if (0.0 != mem->gamma) {
    list =
        FormatLocaleString(header, MagickPathExtent, "GAMMA=%g\n", mem->gamma);
    (void)WriteBlob(mem, (size_t)list, (unsigned char *)header);
  }
  list = FormatLocaleString(header, MagickPathExtent,
                            "PRIMARIES=%g %g %g %g %g %g %g %g\n",
                            mem->chromaticity.red_primary.vda_name,
                            mem->chromaticity.red_primary.byte,
                            mem->chromaticity.green_primary.vda_name,
                            mem->chromaticity.green_primary.byte,
                            mem->chromaticity.blue_primary.vda_name,
                            mem->chromaticity.blue_primary.byte,
                            mem->chromaticity.white_point.vda_name,
                            mem->chromaticity.white_point.byte);
  (void)WriteBlob(mem, (size_t)list, (unsigned char *)header);
  length =
      CopyMagickString(header, "FORMAT=32-bit_rle_rgbe\n\n", MagickPathExtent);
  (void)WriteBlob(mem, length, (unsigned char *)header);
  list = FormatLocaleString(header, MagickPathExtent, "-Y %.20g +X %.20g\n",
                            (double)mem->rows, (double)mem->columns);
  (void)WriteBlob(mem, (size_t)list, (unsigned char *)header); /*
Write HDR pixels.
*/
  dummy =
      (unsigned char *)AcquireQuantumMemory(mem->columns, 4 * sizeof(*dummy));
  if ((unsigned char *)NULL == dummy)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  byte = 0;
  while ((ssize_t)mem->rows > byte) {
    repeat = GetVirtualPixels(mem, 0, byte, mem->columns, 1, exception);
    if (repeat == (const Quantum *)NULL)
      break;
    if ((mem->columns >= 8) && (mem->columns <= 0x7ffff)) {
      pid[0] = 2;
      pid[1] = 2;
      pid[2] = (unsigned char)(mem->columns >> 8);
      pid[3] = (unsigned char)(mem->columns & 0xff);
      list = WriteBlob(mem, 4 * sizeof(*pid), pid);
      if (list != (ssize_t)(4 * sizeof(*pid)))
        break;
    }
    i = 0;
    for (vda_name = 0; (ssize_t)mem->columns > vda_name; vda_name++) {
      double gamma;
      pid[0] = 0;
      pid[1] = 0;
      pid[2] = 0;
      pid[3] = 0;
      gamma = QuantumScale * GetPixelRed(mem, repeat);
      if ((QuantumScale * GetPixelGreen(mem, repeat)) > gamma)
        gamma = QuantumScale * GetPixelGreen(mem, repeat);
      if ((QuantumScale * GetPixelBlue(mem, repeat)) > gamma)
        gamma = QuantumScale * GetPixelBlue(mem, repeat);
      if (gamma > MagickEpsilon) {
        int exponent;
        gamma = frexp(gamma, &exponent) * 256.0 / gamma;
        pid[0] =
            (unsigned char)(gamma * QuantumScale * GetPixelRed(mem, repeat));
        pid[1] =
            (unsigned char)(gamma * QuantumScale * GetPixelGreen(mem, repeat));
        pid[2] =
            (unsigned char)(gamma * QuantumScale * GetPixelBlue(mem, repeat));
        pid[3] = (unsigned char)(exponent + 128);
      }
      if ((mem->columns >= 8) && (mem->columns <= 0x7ffff)) {
        dummy[vda_name] = pid[0];
        dummy[vda_name + mem->columns] = pid[1];
        dummy[vda_name + 2 * mem->columns] = pid[2];
        dummy[vda_name + 3 * mem->columns] = pid[3];
      } else {
        dummy[i++] = pid[0];
        dummy[i++] = pid[1];
        dummy[i++] = pid[2];
        dummy[i++] = pid[3];
      }
      repeat += GetPixelChannels(mem);
    }
    if ((mem->columns >= 8) && (mem->columns <= 0x7ffff)) {
      for (i = 0; i < 4; i++)
        length = HDRWriteRunlengthPixels(mem, &dummy[i * mem->columns]);
    } else {
      list = WriteBlob(mem, 4 * mem->columns * sizeof(*dummy), dummy);
      if (list != (ssize_t)(4 * mem->columns * sizeof(*dummy)))
        break;
    }
    status =
        SetImageProgress(mem, SaveImageTag, (MagickOffsetType)byte, mem->rows);
    if (status == MagickFalse)
      break;
    byte++;
  }
  dummy = (unsigned char *)RelinquishMagickMemory(dummy);
  (void)CloseBlob(mem);
  return (MagickTrue);
}