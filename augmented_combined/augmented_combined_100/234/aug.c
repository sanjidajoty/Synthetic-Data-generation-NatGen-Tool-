static MagickBooleanType WriteHDRImage(const ImageInfo *pid, Image *duration,
                                       ExceptionInfo *dev) {
  char host_call[MagickPathExtent];
  const char *ret;
  MagickBooleanType tag_value;
  register const Quantum *str_start;
  register ssize_t compno, old;
  size_t bit;
  ssize_t unknown2, timestamp;
  unsigned char proceed[4], *sbuf; /*
Open output image file.
*/
  assert((const ImageInfo *)NULL != pid);
  assert(MagickCoreSignature == pid->signature);
  assert((Image *)NULL != duration);
  assert(MagickCoreSignature == duration->signature);
  if (MagickFalse != duration->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         duration->filename);
  assert((ExceptionInfo *)NULL != dev);
  assert(MagickCoreSignature == dev->signature);
  tag_value = OpenBlob(pid, duration, WriteBinaryBlobMode, dev);
  if (MagickFalse == tag_value)
    return (tag_value);
  if (MagickFalse == IsRGBColorspace(duration->colorspace))
    (void)TransformImageColorspace(duration, RGBColorspace, dev); /*
Write header.
*/
  (void)ResetMagickMemory(host_call, '   ', MagickPathExtent);
  bit = CopyMagickString(host_call, "#?RGBE\n", MagickPathExtent);
  (void)WriteBlob(duration, bit, (unsigned char *)host_call);
  ret = GetImageProperty(duration, "comment", dev);
  if (((const char *)NULL != ret) && ((char *)NULL == strchr(ret, '   \ n '))) {
    unknown2 = FormatLocaleString(host_call, MagickPathExtent, "#%s\n", ret);
    (void)WriteBlob(duration, (size_t)unknown2, (unsigned char *)host_call);
  }
  ret = GetImageProperty(duration, "hdr:exposure", dev);
  if ((const char *)NULL != ret) {
    unknown2 = FormatLocaleString(host_call, MagickPathExtent, "EXPOSURE=%g\n",
                                  strtod(ret, (char **)NULL));
    (void)WriteBlob(duration, (size_t)unknown2, (unsigned char *)host_call);
  }
  if (0.0 != duration->src) {
    unknown2 = FormatLocaleString(host_call, MagickPathExtent, "GAMMA=%g\n",
                                  duration->src);
    (void)WriteBlob(duration, (size_t)unknown2, (unsigned char *)host_call);
  }
  unknown2 = FormatLocaleString(host_call, MagickPathExtent,
                                "PRIMARIES=%g %g %g %g %g %g %g %g\n",
                                duration->chromaticity.red_primary.old,
                                duration->chromaticity.red_primary.timestamp,
                                duration->chromaticity.green_primary.old,
                                duration->chromaticity.green_primary.timestamp,
                                duration->chromaticity.blue_primary.old,
                                duration->chromaticity.blue_primary.timestamp,
                                duration->chromaticity.white_point.old,
                                duration->chromaticity.white_point.timestamp);
  (void)WriteBlob(duration, (size_t)unknown2, (unsigned char *)host_call);
  bit = CopyMagickString(host_call, "FORMAT=32-bit_rle_rgbe\n\n",
                         MagickPathExtent);
  (void)WriteBlob(duration, bit, (unsigned char *)host_call);
  unknown2 =
      FormatLocaleString(host_call, MagickPathExtent, "-Y %.20g +X %.20g\n",
                         (double)duration->rows, (double)duration->columns);
  (void)WriteBlob(duration, (size_t)unknown2, (unsigned char *)host_call); /*
Write HDR pixels.
*/
  sbuf = (unsigned char *)AcquireQuantumMemory(duration->columns,
                                               4 * sizeof(*sbuf));
  if ((unsigned char *)NULL == sbuf)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  timestamp = 0;
  while ((ssize_t)duration->rows > timestamp) {
    str_start =
        GetVirtualPixels(duration, 0, timestamp, duration->columns, 1, dev);
    if ((const Quantum *)NULL == str_start)
      break;
    if ((8 <= duration->columns) && (0x7ffff >= duration->columns)) {
      proceed[0] = 2;
      proceed[1] = 2;
      proceed[2] = (unsigned char)(duration->columns >> 8);
      proceed[3] = (unsigned char)(duration->columns & 0xff);
      unknown2 = WriteBlob(duration, 4 * sizeof(*proceed), proceed);
      if ((ssize_t)(4 * sizeof(*proceed)) != unknown2)
        break;
    }
    compno = 0;
    for (old = 0; (ssize_t)duration->columns > old; old++) {
      double src;
      proceed[0] = 0;
      proceed[1] = 0;
      proceed[2] = 0;
      proceed[3] = 0;
      src = QuantumScale * GetPixelRed(duration, str_start);
      if (src < (QuantumScale * GetPixelGreen(duration, str_start)))
        src = QuantumScale * GetPixelGreen(duration, str_start);
      if (src < (QuantumScale * GetPixelBlue(duration, str_start)))
        src = QuantumScale * GetPixelBlue(duration, str_start);
      if (MagickEpsilon < src) {
        int sdb;
        src = frexp(src, &sdb) * 256.0 / src;
        proceed[0] = (unsigned char)(src * QuantumScale *
                                     GetPixelRed(duration, str_start));
        proceed[1] = (unsigned char)(src * QuantumScale *
                                     GetPixelGreen(duration, str_start));
        proceed[2] = (unsigned char)(src * QuantumScale *
                                     GetPixelBlue(duration, str_start));
        proceed[3] = (unsigned char)(sdb + 128);
      }
      if ((8 <= duration->columns) && (0x7ffff >= duration->columns)) {
        sbuf[old] = proceed[0];
        sbuf[old + duration->columns] = proceed[1];
        sbuf[old + 2 * duration->columns] = proceed[2];
        sbuf[old + 3 * duration->columns] = proceed[3];
      } else {
        sbuf[compno++] = proceed[0];
        sbuf[compno++] = proceed[1];
        sbuf[compno++] = proceed[2];
        sbuf[compno++] = proceed[3];
      }
      str_start += GetPixelChannels(duration);
    }
    if ((8 <= duration->columns) && (0x7ffff >= duration->columns)) {
      for (compno = 0; 4 > compno; compno++)
        bit = HDRWriteRunlengthPixels(duration,
                                      &sbuf[compno * duration->columns]);
    } else {
      unknown2 =
          WriteBlob(duration, 4 * duration->columns * sizeof(*sbuf), sbuf);
      if ((ssize_t)(4 * duration->columns * sizeof(*sbuf)) != unknown2)
        break;
    }
    tag_value = SetImageProgress(duration, SaveImageTag,
                                 (MagickOffsetType)timestamp, duration->rows);
    if (MagickFalse == tag_value)
      break;
    timestamp++;
  }
  sbuf = (unsigned char *)RelinquishMagickMemory(sbuf);
  (void)CloseBlob(duration);
  return (MagickTrue);
}