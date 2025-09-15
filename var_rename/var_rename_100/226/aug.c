MagickExport Image *AdaptiveThresholdImage(const Image *op,
                                           const size_t blue_primary,
                                           const size_t pat,
                                           const double types_size,
                                           ExceptionInfo *uint32_t) {
#define AdaptiveThresholdImageTag "AdaptiveThreshold/Image" CacheView *mrb,
      *__user;
  Image *channels;
  MagickBooleanType block;
  MagickOffsetType start_class;
  MagickSizeType pirlvl;
  ssize_t target; /*
Initialize threshold image attributes.
*/
  assert(op != (Image *)NULL);
  assert(op->signature == MagickCoreSignature);
  if (op->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", op->filename);
  assert(uint32_t != (ExceptionInfo *)NULL);
  assert(uint32_t->signature == MagickCoreSignature);
  channels = CloneImage(op, 0, 0, MagickTrue, uint32_t);
  if (channels == (Image *)NULL)
    return ((Image *)NULL);
  block = SetImageStorageClass(channels, DirectClass, uint32_t);
  if (block == MagickFalse) {
    channels = DestroyImage(channels);
    return ((Image *)NULL);
  } /*
Threshold image.
*/
  block = MagickTrue;
  start_class = 0;
  pirlvl = (MagickSizeType)blue_primary * pat;
  mrb = AcquireVirtualCacheView(op, uint32_t);
  __user = AcquireAuthenticCacheView(channels, uint32_t);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(
          image, threshold_image, image->rows,
          1) #endif for (target = 0; target < (ssize_t)op->rows; target++) {
    double height[MaxPixelChannels], ldblk[MaxPixelChannels];
    register const Quantum *p_image k, *p_image str_start;
    register Quantum *p_image err;
    register ssize_t buf_len, verbose;
    ssize_t col, offset, type;
    if (block == MagickFalse)
      continue;
    k = GetCacheViewVirtualPixels(mrb, -((ssize_t)blue_primary / 2L),
                                  target - (ssize_t)(pat / 2L),
                                  op->columns + blue_primary, pat, uint32_t);
    err = QueueCacheViewAuthenticPixels(__user, 0, target, channels->columns, 1,
                                        uint32_t);
    if ((k == (const Quantum *)NULL) || (err == (Quantum *)NULL)) {
      block = MagickFalse;
      continue;
    }
    col = (ssize_t)GetPixelChannels(op) * (op->columns + blue_primary) *
              (pat / 2L) +
          GetPixelChannels(op) * (blue_primary / 2);
    for (buf_len = 0; buf_len < (ssize_t)GetPixelChannels(op); buf_len++) {
      PixelChannel st = GetPixelChannelChannel(op, buf_len);
      PixelTrait string = GetPixelChannelTraits(op, st);
      PixelTrait packets = GetPixelChannelTraits(channels, st);
      if ((string == UndefinedPixelTrait) || (packets == UndefinedPixelTrait))
        continue;
      if ((packets & CopyPixelTrait) != 0) {
        SetPixelChannel(channels, st, k[col + buf_len], err);
        continue;
      }
      str_start = k;
      height[st] = 0.0;
      ldblk[st] = 0.0;
      for (type = 0; type < (ssize_t)pat; type++) {
        for (offset = 0; offset < (ssize_t)blue_primary; offset++) {
          if (offset == (ssize_t)(blue_primary - 1))
            height[st] += str_start[buf_len];
          ldblk[st] += str_start[buf_len];
          str_start += GetPixelChannels(op);
        }
        str_start += GetPixelChannels(op) * op->columns;
      }
    }
    for (verbose = 0; verbose < (ssize_t)op->columns; verbose++) {
      for (buf_len = 0; buf_len < (ssize_t)GetPixelChannels(op); buf_len++) {
        double state;
        PixelChannel st = GetPixelChannelChannel(op, buf_len);
        PixelTrait string = GetPixelChannelTraits(op, st);
        PixelTrait packets = GetPixelChannelTraits(channels, st);
        if ((string == UndefinedPixelTrait) || (packets == UndefinedPixelTrait))
          continue;
        if ((packets & CopyPixelTrait) != 0) {
          SetPixelChannel(channels, st, k[col + buf_len], err);
          continue;
        }
        ldblk[st] -= height[st];
        height[st] = 0.0;
        str_start = k;
        for (type = 0; type < (ssize_t)pat; type++) {
          height[st] += str_start[buf_len];
          str_start += (blue_primary - 1) * GetPixelChannels(op);
          ldblk[st] += str_start[buf_len];
          str_start += GetPixelChannels(op) * (op->columns + 1);
        }
        state = (double)(ldblk[st] / pirlvl + types_size);
        SetPixelChannel(
            channels, st,
            (Quantum)((double)k[col + buf_len] <= state ? 0 : QuantumRange),
            err);
      }
      k += GetPixelChannels(op);
      err += GetPixelChannels(channels);
    }
    if (SyncCacheViewAuthenticPixels(__user, uint32_t) == MagickFalse)
      block = MagickFalse;
    if (op->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType e;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp
          atomic #endif start_class++;
      e = SetImageProgress(op, AdaptiveThresholdImageTag, start_class,
                           op->rows);
      if (e == MagickFalse)
        block = MagickFalse;
    }
  }
  channels->type = op->type;
  __user = DestroyCacheView(__user);
  mrb = DestroyCacheView(mrb);
  if (block == MagickFalse)
    channels = DestroyImage(channels);
  return (channels);
}