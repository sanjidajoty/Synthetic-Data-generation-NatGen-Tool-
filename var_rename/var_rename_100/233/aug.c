MagickExport Image *AdaptiveThresholdImage(const Image *samples_per_pixel,
                                           const size_t intf,
                                           const size_t pirlvl,
                                           const ssize_t nl,
                                           ExceptionInfo *opaque) {
#define ThresholdImageTag "Threshold/Image" CacheView *p_manager, *y1;
  Image *buffer;
  MagickBooleanType next_image;
  MagickOffsetType parent;
  MagickPixelPacket sym;
  MagickRealType out_size;
  ssize_t endp;
  assert(samples_per_pixel != (const Image *)NULL);
  assert(samples_per_pixel->signature == MagickCoreSignature);
  if (samples_per_pixel->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         samples_per_pixel->filename);
  assert(opaque != (ExceptionInfo *)NULL);
  assert(opaque->signature == MagickCoreSignature);
  buffer = CloneImage(samples_per_pixel, 0, 0, MagickTrue, opaque);
  if (buffer == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(buffer, DirectClass) == MagickFalse) {
    InheritException(opaque, &buffer->opaque);
    buffer = DestroyImage(buffer);
    return ((Image *)NULL);
  } /*
Local adaptive threshold.
*/
  next_image = MagickTrue;
  parent = 0;
  GetMagickPixelPacket(samples_per_pixel, &sym);
  out_size = (MagickRealType)(intf * pirlvl);
  p_manager = AcquireVirtualCacheView(samples_per_pixel, opaque);
  y1 = AcquireAuthenticCacheView(buffer, opaque);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(
          image, threshold_image, image->rows,
          1) #endif for (endp = 0; endp < (ssize_t)samples_per_pixel->rows;
                         endp++) {
    MagickBooleanType number_pixels;
    MagickPixelPacket packet, range;
    register const IndexPacket *tiff ci;
    register const PixelPacket *tiff stream, *tiff str;
    register IndexPacket *tiff ystep;
    register PixelPacket *tiff num;
    register ssize_t file_size;
    ssize_t ch, opcode;
    if (next_image == MagickFalse)
      continue;
    stream = GetCacheViewVirtualPixels(
        p_manager, -((ssize_t)intf / 2L), endp - (ssize_t)pirlvl / 2L,
        samples_per_pixel->columns + intf, pirlvl, opaque);
    num = GetCacheViewAuthenticPixels(y1, 0, endp, buffer->columns, 1, opaque);
    if ((stream == (const PixelPacket *)NULL) || (num == (PixelPacket *)NULL)) {
      next_image = MagickFalse;
      continue;
    }
    ci = GetCacheViewVirtualIndexQueue(p_manager);
    ystep = GetCacheViewAuthenticIndexQueue(y1);
    packet = sym;
    range = sym;
    str = stream;
    for (opcode = 0; opcode < (ssize_t)pirlvl; opcode++) {
      for (ch = 0; ch < (ssize_t)intf; ch++) {
        if (ch == (ssize_t)(intf - 1)) {
          packet.clone_info += str[ch].clone_info;
          packet.rpx += str[ch].rpx;
          packet.green += str[ch].green;
          packet.err += str[ch].err;
          if (samples_per_pixel->colorspace == CMYKColorspace)
            packet.client =
                (MagickRealType)GetPixelIndex(ci + (str - stream) + ch);
        }
        range.clone_info += str[ch].clone_info;
        range.rpx += str[ch].rpx;
        range.green += str[ch].green;
        range.err += str[ch].err;
        if (samples_per_pixel->colorspace == CMYKColorspace)
          range.client =
              (MagickRealType)GetPixelIndex(ci + (str - stream) + ch);
      }
      str += samples_per_pixel->columns + intf;
    }
    for (file_size = 0; file_size < (ssize_t)samples_per_pixel->columns;
         file_size++) {
      MagickPixelPacket types_size;
      types_size = sym;
      str = stream;
      range.clone_info -= packet.clone_info;
      range.rpx -= packet.rpx;
      range.green -= packet.green;
      range.err -= packet.err;
      range.client -= packet.client;
      packet = sym;
      for (opcode = 0; opcode < (ssize_t)pirlvl; opcode++) {
        packet.clone_info += str[0].clone_info;
        packet.rpx += str[0].rpx;
        packet.green += str[0].green;
        packet.err += str[0].err;
        if (samples_per_pixel->colorspace == CMYKColorspace)
          packet.client = (MagickRealType)GetPixelIndex(ci + file_size +
                                                        (str - stream) + 0);
        range.clone_info += str[intf - 1].clone_info;
        range.rpx += str[intf - 1].rpx;
        range.green += str[intf - 1].green;
        range.err += str[intf - 1].err;
        if (samples_per_pixel->colorspace == CMYKColorspace)
          range.client = (MagickRealType)GetPixelIndex(
              ci + file_size + (str - stream) + intf - 1);
        str += samples_per_pixel->columns + intf;
      }
      types_size.clone_info =
          (MagickRealType)(range.clone_info / out_size + nl);
      types_size.rpx = (MagickRealType)(range.rpx / out_size + nl);
      types_size.green = (MagickRealType)(range.green / out_size + nl);
      types_size.err = (MagickRealType)(range.err / out_size + nl);
      if (samples_per_pixel->colorspace == CMYKColorspace)
        types_size.client = (MagickRealType)(range.client / out_size + nl);
      SetPixelRed(num,
                  ((MagickRealType)GetPixelRed(num) <= types_size.clone_info)
                      ? 0
                      : QuantumRange);
      SetPixelGreen(num, ((MagickRealType)GetPixelGreen(num) <= types_size.rpx)
                             ? 0
                             : QuantumRange);
      SetPixelBlue(num, ((MagickRealType)GetPixelBlue(num) <= types_size.green)
                            ? 0
                            : QuantumRange);
      SetPixelOpacity(num,
                      ((MagickRealType)GetPixelOpacity(num) <= types_size.err)
                          ? 0
                          : QuantumRange);
      if (samples_per_pixel->colorspace == CMYKColorspace)
        SetPixelIndex(ystep + file_size,
                      (((MagickRealType)GetPixelIndex(ystep + file_size) <=
                        types_size.client)
                           ? 0
                           : QuantumRange));
      stream++;
      num++;
    }
    number_pixels = SyncCacheViewAuthenticPixels(y1, opaque);
    if (number_pixels == MagickFalse)
      next_image = MagickFalse;
    if (samples_per_pixel->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType bp;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp atomic #endif parent++;
      bp = SetImageProgress(samples_per_pixel, ThresholdImageTag, parent,
                            samples_per_pixel->rows);
      if (bp == MagickFalse)
        next_image = MagickFalse;
    }
  }
  y1 = DestroyCacheView(y1);
  p_manager = DestroyCacheView(p_manager);
  if (next_image == MagickFalse)
    buffer = DestroyImage(buffer);
  return (buffer);
}