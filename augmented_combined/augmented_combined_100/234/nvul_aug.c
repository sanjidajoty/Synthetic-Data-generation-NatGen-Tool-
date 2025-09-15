static MagickBooleanType WriteHDRImage(const ImageInfo *priv, Image *net,
                                       ExceptionInfo *x1) {
  char p_manager[MagickPathExtent];
  const char *properties;
  MagickBooleanType data_size;
  register const Quantum *protocol;
  register ssize_t type, parent;
  size_t obj;
  ssize_t pmt, sb;
  unsigned char columns[4], *shdr; /*
Open output image file.
*/
  assert((const ImageInfo *)NULL != priv);
  assert(MagickCoreSignature == priv->signature);
  assert((Image *)NULL != net);
  assert(MagickCoreSignature == net->signature);
  if (MagickFalse != net->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", net->filename);
  assert((ExceptionInfo *)NULL != x1);
  assert(MagickCoreSignature == x1->signature);
  data_size = OpenBlob(priv, net, WriteBinaryBlobMode, x1);
  if (MagickFalse == data_size)
    return (data_size);
  if (MagickFalse == IsRGBColorspace(net->colorspace))
    (void)TransformImageColorspace(net, RGBColorspace, x1); /*
Write header.
*/
  (void)ResetMagickMemory(p_manager, '   ', MagickPathExtent);
  obj = CopyMagickString(p_manager, "#?RGBE\n", MagickPathExtent);
  (void)WriteBlob(net, obj, (unsigned char *)p_manager);
  properties = GetImageProperty(net, "comment", x1);
  if (((const char *)NULL != properties) &&
      ((char *)NULL == strchr(properties, '   \ n '))) {
    pmt = FormatLocaleString(p_manager, MagickPathExtent, "#%s\n", properties);
    (void)WriteBlob(net, (size_t)pmt, (unsigned char *)p_manager);
  }
  properties = GetImageProperty(net, "hdr:exposure", x1);
  if ((const char *)NULL != properties) {
    pmt = FormatLocaleString(p_manager, MagickPathExtent, "EXPOSURE=%g\n",
                             strtod(properties, (char **)NULL));
    (void)WriteBlob(net, (size_t)pmt, (unsigned char *)p_manager);
  }
  if (0.0 != net->avail_out) {
    pmt = FormatLocaleString(p_manager, MagickPathExtent, "GAMMA=%g\n",
                             net->avail_out);
    (void)WriteBlob(net, (size_t)pmt, (unsigned char *)p_manager);
  }
  pmt = FormatLocaleString(
      p_manager, MagickPathExtent, "PRIMARIES=%g %g %g %g %g %g %g %g\n",
      net->chromaticity.red_primary.parent, net->chromaticity.red_primary.sb,
      net->chromaticity.green_primary.parent,
      net->chromaticity.green_primary.sb, net->chromaticity.blue_primary.parent,
      net->chromaticity.blue_primary.sb, net->chromaticity.white_point.parent,
      net->chromaticity.white_point.sb);
  (void)WriteBlob(net, (size_t)pmt, (unsigned char *)p_manager);
  obj = CopyMagickString(p_manager, "FORMAT=32-bit_rle_rgbe\n\n",
                         MagickPathExtent);
  (void)WriteBlob(net, obj, (unsigned char *)p_manager);
  pmt = FormatLocaleString(p_manager, MagickPathExtent, "-Y %.20g +X %.20g\n",
                           (double)net->rows, (double)net->columns);
  (void)WriteBlob(net, (size_t)pmt, (unsigned char *)p_manager); /*
Write HDR pixels.
*/
  shdr = (unsigned char *)AcquireQuantumMemory(net->columns + 128,
                                               4 * sizeof(*shdr));
  if ((unsigned char *)NULL == shdr)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  (void)ResetMagickMemory(shdr, 0, 4 * (net->columns + 128) * sizeof(*shdr));
  for (sb = 0; (ssize_t)net->rows > sb; sb++) {
    protocol = GetVirtualPixels(net, 0, sb, net->columns, 1, x1);
    if ((const Quantum *)NULL == protocol)
      break;
    if ((8 <= net->columns) && (0x7ffff >= net->columns)) {
      columns[0] = 2;
      columns[1] = 2;
      columns[2] = (unsigned char)(net->columns >> 8);
      columns[3] = (unsigned char)(net->columns & 0xff);
      pmt = WriteBlob(net, 4 * sizeof(*columns), columns);
      if ((ssize_t)(4 * sizeof(*columns)) != pmt)
        break;
    }
    type = 0;
    parent = 0;
    while ((ssize_t)net->columns > parent) {
      double avail_out;
      columns[0] = 0;
      columns[1] = 0;
      columns[2] = 0;
      columns[3] = 0;
      avail_out = QuantumScale * GetPixelRed(net, protocol);
      if (avail_out < (QuantumScale * GetPixelGreen(net, protocol)))
        avail_out = QuantumScale * GetPixelGreen(net, protocol);
      if (avail_out < (QuantumScale * GetPixelBlue(net, protocol)))
        avail_out = QuantumScale * GetPixelBlue(net, protocol);
      if (MagickEpsilon < avail_out) {
        int entries;
        avail_out = frexp(avail_out, &entries) * 256.0 / avail_out;
        columns[0] = (unsigned char)(avail_out * QuantumScale *
                                     GetPixelRed(net, protocol));
        columns[1] = (unsigned char)(avail_out * QuantumScale *
                                     GetPixelGreen(net, protocol));
        columns[2] = (unsigned char)(avail_out * QuantumScale *
                                     GetPixelBlue(net, protocol));
        columns[3] = (unsigned char)(entries + 128);
      }
      if ((8 <= net->columns) && (0x7ffff >= net->columns)) {
        shdr[parent] = columns[0];
        shdr[parent + net->columns] = columns[1];
        shdr[parent + 2 * net->columns] = columns[2];
        shdr[parent + 3 * net->columns] = columns[3];
      } else {
        shdr[type++] = columns[0];
        shdr[type++] = columns[1];
        shdr[type++] = columns[2];
        shdr[type++] = columns[3];
      }
      protocol += GetPixelChannels(net);
      parent++;
    }
    if ((8 <= net->columns) && (0x7ffff >= net->columns)) {
      type = 0;
      while (4 > type) {
        obj = HDRWriteRunlengthPixels(net, &shdr[type * net->columns]);
        type++;
      }
    } else {
      pmt = WriteBlob(net, 4 * net->columns * sizeof(*shdr), shdr);
      if ((ssize_t)(4 * net->columns * sizeof(*shdr)) != pmt)
        break;
    }
    data_size =
        SetImageProgress(net, SaveImageTag, (MagickOffsetType)sb, net->rows);
    if (MagickFalse == data_size)
      break;
  }
  shdr = (unsigned char *)RelinquishMagickMemory(shdr);
  (void)CloseBlob(net);
  return (MagickTrue);
}