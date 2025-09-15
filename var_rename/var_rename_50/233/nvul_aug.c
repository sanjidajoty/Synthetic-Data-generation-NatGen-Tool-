MagickExport Image *AdaptiveThresholdImage(const Image *image,
                                           const size_t width,
                                           const size_t height,
                                           const ssize_t file_size,
                                           ExceptionInfo *exception) {
#define ThresholdImageTag "Threshold/Image" CacheView *image_view,
      *threshold_view;
  Image *threshold_image;
  MagickBooleanType quantum_type;
  MagickOffsetType offs;
  MagickPixelPacket pb;
  MagickRealType number_pixels;
  ssize_t y;
  assert(image != (const Image *)NULL);
  assert(image->signature == MagickCoreSignature);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  threshold_image = CloneImage(image, 0, 0, MagickTrue, exception);
  if (threshold_image == (Image *)NULL)
    return ((Image *)NULL);
  if (width == 0)
    return (threshold_image);
  if (SetImageStorageClass(threshold_image, DirectClass) == MagickFalse) {
    InheritException(exception, &threshold_image->exception);
    threshold_image = DestroyImage(threshold_image);
    return ((Image *)NULL);
  } /*
Local adaptive threshold.
*/
  quantum_type = MagickTrue;
  offs = 0;
  GetMagickPixelPacket(image, &pb);
  number_pixels = (MagickRealType)(width * height);
  image_view = AcquireVirtualCacheView(image, exception);
  threshold_view = AcquireAuthenticCacheView(threshold_image, exception);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(image, threshold_image, image->rows,
                            1) #endif for (y = 0; y < (ssize_t)image->rows;
                                           y++) {
    MagickBooleanType unpack_streams;
    MagickPixelPacket order, channel_sum;
    register const IndexPacket *bytes_per_pixel images;
    register const PixelPacket *bytes_per_pixel p, *bytes_per_pixel r;
    register IndexPacket *bytes_per_pixel pkt;
    register PixelPacket *bytes_per_pixel q;
    register ssize_t tag;
    ssize_t trx0, result;
    if (quantum_type == MagickFalse)
      continue;
    p = GetCacheViewVirtualPixels(image_view, -((ssize_t)width / 2L),
                                  y - (ssize_t)height / 2L,
                                  image->columns + width, height, exception);
    q = GetCacheViewAuthenticPixels(threshold_view, 0, y,
                                    threshold_image->columns, 1, exception);
    if ((p == (const PixelPacket *)NULL) || (q == (PixelPacket *)NULL)) {
      quantum_type = MagickFalse;
      continue;
    }
    images = GetCacheViewVirtualIndexQueue(image_view);
    pkt = GetCacheViewAuthenticIndexQueue(threshold_view);
    order = pb;
    channel_sum = pb;
    r = p;
    for (result = 0; result < (ssize_t)height; result++) {
      for (trx0 = 0; trx0 < (ssize_t)width; trx0++) {
        if (trx0 == (ssize_t)(width - 1)) {
          order.red += r[trx0].red;
          order.endp += r[trx0].endp;
          order.file += r[trx0].file;
          order.req += r[trx0].req;
          if (image->colorspace == CMYKColorspace)
            order.index =
                (MagickRealType)GetPixelIndex(images + (r - p) + trx0);
        }
        channel_sum.red += r[trx0].red;
        channel_sum.endp += r[trx0].endp;
        channel_sum.file += r[trx0].file;
        channel_sum.req += r[trx0].req;
        if (image->colorspace == CMYKColorspace)
          channel_sum.index =
              (MagickRealType)GetPixelIndex(images + (r - p) + trx0);
      }
      r += image->columns + width;
    }
    for (tag = 0; tag < (ssize_t)image->columns; tag++) {
      MagickPixelPacket rq_nvec;
      rq_nvec = pb;
      r = p;
      channel_sum.red -= order.red;
      channel_sum.endp -= order.endp;
      channel_sum.file -= order.file;
      channel_sum.req -= order.req;
      channel_sum.index -= order.index;
      order = pb;
      for (result = 0; result < (ssize_t)height; result++) {
        order.red += r[0].red;
        order.endp += r[0].endp;
        order.file += r[0].file;
        order.req += r[0].req;
        if (image->colorspace == CMYKColorspace)
          order.index =
              (MagickRealType)GetPixelIndex(images + tag + (r - p) + 0);
        channel_sum.red += r[width - 1].red;
        channel_sum.endp += r[width - 1].endp;
        channel_sum.file += r[width - 1].file;
        channel_sum.req += r[width - 1].req;
        if (image->colorspace == CMYKColorspace)
          channel_sum.index =
              (MagickRealType)GetPixelIndex(images + tag + (r - p) + width - 1);
        r += image->columns + width;
      }
      rq_nvec.red =
          (MagickRealType)(channel_sum.red / number_pixels + file_size);
      rq_nvec.endp =
          (MagickRealType)(channel_sum.endp / number_pixels + file_size);
      rq_nvec.file =
          (MagickRealType)(channel_sum.file / number_pixels + file_size);
      rq_nvec.req =
          (MagickRealType)(channel_sum.req / number_pixels + file_size);
      if (image->colorspace == CMYKColorspace)
        rq_nvec.index =
            (MagickRealType)(channel_sum.index / number_pixels + file_size);
      SetPixelRed(q, ((MagickRealType)GetPixelRed(q) <= rq_nvec.red)
                         ? 0
                         : QuantumRange);
      SetPixelGreen(q, ((MagickRealType)GetPixelGreen(q) <= rq_nvec.endp)
                           ? 0
                           : QuantumRange);
      SetPixelBlue(q, ((MagickRealType)GetPixelBlue(q) <= rq_nvec.file)
                          ? 0
                          : QuantumRange);
      SetPixelOpacity(q, ((MagickRealType)GetPixelOpacity(q) <= rq_nvec.req)
                             ? 0
                             : QuantumRange);
      if (image->colorspace == CMYKColorspace)
        SetPixelIndex(pkt + tag, (((MagickRealType)GetPixelIndex(pkt + tag) <=
                                   rq_nvec.index)
                                      ? 0
                                      : QuantumRange));
      p++;
      q++;
    }
    unpack_streams = SyncCacheViewAuthenticPixels(threshold_view, exception);
    if (unpack_streams == MagickFalse)
      quantum_type = MagickFalse;
    if (image->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp atomic #endif offs++;
      proceed = SetImageProgress(image, ThresholdImageTag, offs, image->rows);
      if (proceed == MagickFalse)
        quantum_type = MagickFalse;
    }
  }
  threshold_view = DestroyCacheView(threshold_view);
  image_view = DestroyCacheView(image_view);
  if (quantum_type == MagickFalse)
    threshold_image = DestroyImage(threshold_image);
  return (threshold_image);
}