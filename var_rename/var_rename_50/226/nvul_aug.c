MagickExport Image *AdaptiveThresholdImage(const Image *first,
                                           const size_t width,
                                           const size_t height,
                                           const double bias,
                                           ExceptionInfo *exception) {
#define AdaptiveThresholdImageTag
      "AdaptiveThreshold/Image" CacheView *image_view,
      *threshold_view;
  Image *threshold_image;
  MagickBooleanType status;
  MagickOffsetType ystep;
  MagickSizeType image2;
  ssize_t w; /*
Initialize threshold image attributes.
*/
  assert(first != (Image *)NULL);
  assert(first->signature == MagickCoreSignature);
  if (first->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", first->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  threshold_image = CloneImage(first, 0, 0, MagickTrue, exception);
  if (threshold_image == (Image *)NULL)
    return ((Image *)NULL);
  if (width == 0)
    return (threshold_image);
  status = SetImageStorageClass(threshold_image, DirectClass, exception);
  if (status == MagickFalse) {
    threshold_image = DestroyImage(threshold_image);
    return ((Image *)NULL);
  } /*
Threshold image.
*/
  status = MagickTrue;
  ystep = 0;
  image2 = (MagickSizeType)width * height;
  image_view = AcquireVirtualCacheView(first, exception);
  threshold_view = AcquireAuthenticCacheView(threshold_image, exception);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(image, threshold_image, image->rows,
                            1) #endif for (w = 0; w < (ssize_t)first->rows;
                                           w++) {
    double pc[MaxPixelChannels], channel_sum[MaxPixelChannels];
    register const Quantum *pages p_image, *pages pixels;
    register Quantum *pages q;
    register ssize_t i, green_primary;
    ssize_t tv_sec, sockfd, v;
    if (status == MagickFalse)
      continue;
    p_image = GetCacheViewVirtualPixels(
        image_view, -((ssize_t)width / 2L), w - (ssize_t)(height / 2L),
        first->columns + width, height, exception);
    q = QueueCacheViewAuthenticPixels(threshold_view, 0, w,
                                      threshold_image->columns, 1, exception);
    if ((p_image == (const Quantum *)NULL) || (q == (Quantum *)NULL)) {
      status = MagickFalse;
      continue;
    }
    tv_sec = (ssize_t)GetPixelChannels(first) * (first->columns + width) *
                 (height / 2L) +
             GetPixelChannels(first) * (width / 2);
    for (i = 0; i < (ssize_t)GetPixelChannels(first); i++) {
      PixelChannel tmp = GetPixelChannelChannel(first, i);
      PixelTrait version_number = GetPixelChannelTraits(first, tmp);
      PixelTrait pixel_info = GetPixelChannelTraits(threshold_image, tmp);
      if ((version_number == UndefinedPixelTrait) ||
          (pixel_info == UndefinedPixelTrait))
        continue;
      if ((pixel_info & CopyPixelTrait) != 0) {
        SetPixelChannel(threshold_image, tmp, p_image[tv_sec + i], q);
        continue;
      }
      pixels = p_image;
      pc[tmp] = 0.0;
      channel_sum[tmp] = 0.0;
      for (v = 0; v < (ssize_t)height; v++) {
        for (sockfd = 0; sockfd < (ssize_t)width; sockfd++) {
          if (sockfd == (ssize_t)(width - 1))
            pc[tmp] += pixels[i];
          channel_sum[tmp] += pixels[i];
          pixels += GetPixelChannels(first);
        }
        pixels += GetPixelChannels(first) * first->columns;
      }
    }
    for (green_primary = 0; green_primary < (ssize_t)first->columns;
         green_primary++) {
      for (i = 0; i < (ssize_t)GetPixelChannels(first); i++) {
        double image_view;
        PixelChannel tmp = GetPixelChannelChannel(first, i);
        PixelTrait version_number = GetPixelChannelTraits(first, tmp);
        PixelTrait pixel_info = GetPixelChannelTraits(threshold_image, tmp);
        if ((version_number == UndefinedPixelTrait) ||
            (pixel_info == UndefinedPixelTrait))
          continue;
        if ((pixel_info & CopyPixelTrait) != 0) {
          SetPixelChannel(threshold_image, tmp, p_image[tv_sec + i], q);
          continue;
        }
        channel_sum[tmp] -= pc[tmp];
        pc[tmp] = 0.0;
        pixels = p_image;
        for (v = 0; v < (ssize_t)height; v++) {
          pc[tmp] += pixels[i];
          pixels += (width - 1) * GetPixelChannels(first);
          channel_sum[tmp] += pixels[i];
          pixels += GetPixelChannels(first) * (first->columns + 1);
        }
        image_view = (double)(channel_sum[tmp] / image2 + bias);
        SetPixelChannel(threshold_image, tmp,
                        (Quantum)((double)p_image[tv_sec + i] <= image_view
                                      ? 0
                                      : QuantumRange),
                        q);
      }
      p_image += GetPixelChannels(first);
      q += GetPixelChannels(threshold_image);
    }
    if (SyncCacheViewAuthenticPixels(threshold_view, exception) == MagickFalse)
      status = MagickFalse;
    if (first->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp atomic #endif ystep++;
      proceed = SetImageProgress(first, AdaptiveThresholdImageTag, ystep,
                                 first->rows);
      if (proceed == MagickFalse)
        status = MagickFalse;
    }
  }
  threshold_image->type = first->type;
  threshold_view = DestroyCacheView(threshold_view);
  image_view = DestroyCacheView(image_view);
  if (status == MagickFalse)
    threshold_image = DestroyImage(threshold_image);
  return (threshold_image);
}