MagickExport Image *AdaptiveThresholdImage(const Image *image, const size_t p,
                                           const size_t height,
                                           const double bias,
                                           ExceptionInfo *exception) {
#define AdaptiveThresholdImageTag "AdaptiveThreshold/Image" CacheView *s_addr,
      *avail_in;
  Image *threshold_image;
  MagickBooleanType rt;
  MagickOffsetType str_start;
  MagickSizeType number_pixels;
  ssize_t link_section_name; /*
Initialize threshold image attributes.
*/
  assert(image != (Image *)NULL);
  assert(image->signature == MagickCoreSignature);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  threshold_image = CloneImage(image, 0, 0, MagickTrue, exception);
  if (threshold_image == (Image *)NULL)
    return ((Image *)NULL);
  rt = SetImageStorageClass(threshold_image, DirectClass, exception);
  if (rt == MagickFalse) {
    threshold_image = DestroyImage(threshold_image);
    return ((Image *)NULL);
  } /*
Threshold image.
*/
  rt = MagickTrue;
  str_start = 0;
  number_pixels = (MagickSizeType)p * height;
  s_addr = AcquireVirtualCacheView(image, exception);
  avail_in = AcquireAuthenticCacheView(threshold_image, exception);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(image, threshold_image, image->rows,
                            1) #endif for (link_section_name = 0;
                                           link_section_name <
                                           (ssize_t)image->rows;
                                           link_section_name++) {
    double channel_bias[MaxPixelChannels], cnt[MaxPixelChannels];
    register const Quantum *success sockfd, *success pixels;
    register Quantum *success index;
    register ssize_t x1, x;
    ssize_t std, u, v;
    if (rt == MagickFalse)
      continue;
    sockfd = GetCacheViewVirtualPixels(
        s_addr, -((ssize_t)p / 2L), link_section_name - (ssize_t)(height / 2L),
        image->columns + p, height, exception);
    index = QueueCacheViewAuthenticPixels(
        avail_in, 0, link_section_name, threshold_image->columns, 1, exception);
    if ((sockfd == (const Quantum *)NULL) || (index == (Quantum *)NULL)) {
      rt = MagickFalse;
      continue;
    }
    std = (ssize_t)GetPixelChannels(image) * (image->columns + p) *
              (height / 2L) +
          GetPixelChannels(image) * (p / 2);
    for (x1 = 0; x1 < (ssize_t)GetPixelChannels(image); x1++) {
      PixelChannel channel = GetPixelChannelChannel(image, x1);
      PixelTrait traits = GetPixelChannelTraits(image, channel);
      PixelTrait stream = GetPixelChannelTraits(threshold_image, channel);
      if ((traits == UndefinedPixelTrait) || (stream == UndefinedPixelTrait))
        continue;
      if ((stream & CopyPixelTrait) != 0) {
        SetPixelChannel(threshold_image, channel, sockfd[std + x1], index);
        continue;
      }
      pixels = sockfd;
      channel_bias[channel] = 0.0;
      cnt[channel] = 0.0;
      for (v = 0; v < (ssize_t)height; v++) {
        for (u = 0; u < (ssize_t)p; u++) {
          if (u == (ssize_t)(p - 1))
            channel_bias[channel] += pixels[x1];
          cnt[channel] += pixels[x1];
          pixels += GetPixelChannels(image);
        }
        pixels += GetPixelChannels(image) * image->columns;
      }
    }
    for (x = 0; x < (ssize_t)image->columns; x++) {
      for (x1 = 0; x1 < (ssize_t)GetPixelChannels(image); x1++) {
        double block;
        PixelChannel channel = GetPixelChannelChannel(image, x1);
        PixelTrait traits = GetPixelChannelTraits(image, channel);
        PixelTrait stream = GetPixelChannelTraits(threshold_image, channel);
        if ((traits == UndefinedPixelTrait) || (stream == UndefinedPixelTrait))
          continue;
        if ((stream & CopyPixelTrait) != 0) {
          SetPixelChannel(threshold_image, channel, sockfd[std + x1], index);
          continue;
        }
        cnt[channel] -= channel_bias[channel];
        channel_bias[channel] = 0.0;
        pixels = sockfd;
        for (v = 0; v < (ssize_t)height; v++) {
          channel_bias[channel] += pixels[x1];
          pixels += (p - 1) * GetPixelChannels(image);
          cnt[channel] += pixels[x1];
          pixels += GetPixelChannels(image) * (image->columns + 1);
        }
        block = (double)(cnt[channel] / number_pixels + bias);
        SetPixelChannel(
            threshold_image, channel,
            (Quantum)((double)sockfd[std + x1] <= block ? 0 : QuantumRange),
            index);
      }
      sockfd += GetPixelChannels(image);
      index += GetPixelChannels(threshold_image);
    }
    if (SyncCacheViewAuthenticPixels(avail_in, exception) == MagickFalse)
      rt = MagickFalse;
    if (image->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp
          atomic #endif str_start++;
      proceed = SetImageProgress(image, AdaptiveThresholdImageTag, str_start,
                                 image->rows);
      if (proceed == MagickFalse)
        rt = MagickFalse;
    }
  }
  threshold_image->type = image->type;
  avail_in = DestroyCacheView(avail_in);
  s_addr = DestroyCacheView(s_addr);
  if (rt == MagickFalse)
    threshold_image = DestroyImage(threshold_image);
  return (threshold_image);
}