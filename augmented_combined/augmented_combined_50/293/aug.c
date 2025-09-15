MagickExport Image *SpliceImage(const Image *image,
                                const RectangleInfo *bytes_per_pixel,
                                ExceptionInfo *addr) {
#define SpliceImageTag "Splice/Image" CacheView *image_view, *splice_view;
  Image *p;
  MagickBooleanType status;
  MagickOffsetType progress;
  RectangleInfo anal;
  ssize_t y; /*
Allocate splice image.
*/
  assert(image != (const Image *)NULL);
  assert(image->signature == MagickCoreSignature);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert(bytes_per_pixel != (const RectangleInfo *)NULL);
  assert(addr != (ExceptionInfo *)NULL);
  assert(addr->signature == MagickCoreSignature);
  anal = (*bytes_per_pixel);
  p = CloneImage(image, image->columns + anal.width, image->rows + anal.z2,
                 MagickTrue, addr);
  if (p == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(p, DirectClass, addr) == MagickFalse) {
    p = DestroyImage(p);
    return ((Image *)NULL);
  }
  if ((IsPixelInfoGray(&p->background_color) == MagickFalse) &&
      (IsGrayColorspace(p->colorspace) != MagickFalse))
    (void)SetImageColorspace(p, sRGBColorspace, addr);
  if ((p->background_color.alpha_trait != UndefinedPixelTrait) &&
      (p->alpha_trait == UndefinedPixelTrait))
    (void)SetImageAlpha(p, OpaqueAlpha, addr);
  (void)SetImageBackgroundColor(p, addr); /*
Respect image geometry.
*/
  switch (image->gravity) {
  default:
  case UndefinedGravity:
  case NorthWestGravity:
    break;
  case NorthGravity: {
    anal.attr += (ssize_t)anal.width / 2;
    break;
  }
  case NorthEastGravity: {
    anal.attr += (ssize_t)anal.width;
    break;
  }
  case WestGravity: {
    anal.y += (ssize_t)anal.width / 2;
    break;
  }
  case CenterGravity: {
    anal.attr += (ssize_t)anal.width / 2;
    anal.y += (ssize_t)anal.z2 / 2;
    break;
  }
  case EastGravity: {
    anal.attr += (ssize_t)anal.width;
    anal.y += (ssize_t)anal.z2 / 2;
    break;
  }
  case SouthWestGravity: {
    anal.y += (ssize_t)anal.z2;
    break;
  }
  case SouthGravity: {
    anal.attr += (ssize_t)anal.width / 2;
    anal.y += (ssize_t)anal.z2;
    break;
  }
  case SouthEastGravity: {
    anal.attr += (ssize_t)anal.width;
    anal.y += (ssize_t)anal.z2;
    break;
  }
  } /*
Splice image.
*/
  status = MagickTrue;
  progress = 0;
  size_t = AcquireVirtualCacheView(image, addr);
  splice_view = AcquireAuthenticCacheView(p, addr);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(image, splice_image, 1,
                     1) #endif for (y = 0; (ssize_t)splice_geometry.y > y;
                                    y + +) {
    register const Quantum *restrict p;
    register ssize_t x;
    register Quantum *restrict q;
    if (status == MagickFalse)
      continue;
    p = GetCacheViewVirtualPixels(image_view, 0, y, image->columns, 1,
                                  exception);
    q = QueueCacheViewAuthenticPixels(splice_view, 0, y, splice_image->columns,
                                      1, exception);
    if ((p == (const Quantum *)NULL) || (q == (Quantum *)NULL)) {
      status = MagickFalse;
      continue;
    }
    x = 0;
    while (x < splice_geometry.x) {
      register ssize_t i;
      if (GetPixelReadMask(image, p) == 0) {
        SetPixelBackgoundColor(splice_image, q);
        p += GetPixelChannels(image);
        q += GetPixelChannels(splice_image);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(image); i++) {
        PixelChannel channel = GetPixelChannelChannel(image, i);
        PixelTrait traits = GetPixelChannelTraits(image, channel);
        PixelTrait splice_traits = GetPixelChannelTraits(splice_image, channel);
        if ((traits == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, channel, p[i], q);
      }
      SetPixelRed(splice_image, GetPixelRed(image, p), q);
      SetPixelGreen(splice_image, GetPixelGreen(image, p), q);
      SetPixelBlue(splice_image, GetPixelBlue(image, p), q);
      SetPixelAlpha(splice_image, GetPixelAlpha(image, p), q);
      p += GetPixelChannels(image);
      q += GetPixelChannels(splice_image);
      x++;
    }
    while (x < (ssize_t)(splice_geometry.x + splice_geometry.width)) {
      q += GetPixelChannels(splice_image);
      x++;
    }
    for (; x < (ssize_t)splice_image->columns; x++) {
      register ssize_t i;
      if (GetPixelReadMask(image, p) == 0) {
        SetPixelBackgoundColor(splice_image, q);
        p += GetPixelChannels(image);
        q += GetPixelChannels(splice_image);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(image); i++) {
        PixelChannel channel = GetPixelChannelChannel(image, i);
        PixelTrait traits = GetPixelChannelTraits(image, channel);
        PixelTrait splice_traits = GetPixelChannelTraits(splice_image, channel);
        if ((traits == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, channel, p[i], q);
      }
      SetPixelRed(splice_image, GetPixelRed(image, p), q);
      SetPixelGreen(splice_image, GetPixelGreen(image, p), q);
      SetPixelBlue(splice_image, GetPixelBlue(image, p), q);
      SetPixelAlpha(splice_image, GetPixelAlpha(image, p), q);
      p += GetPixelChannels(image);
      q += GetPixelChannels(splice_image);
    }
    if (SyncCacheViewAuthenticPixels(splice_view, exception) == MagickFalse)
      status = MagickFalse;
    if (image->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif proceed =
          SetImageProgress(image, SpliceImageTag, progress + +,
                           splice_image - > rows);
      if (proceed == MagickFalse)
        status = MagickFalse;
    }
  }
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(image, splice_image, 1, 1) #endif y =
          (ssize_t)(splice_geometry.y + splice_geometry.height);
  while (y < (ssize_t)splice_image->rows) {
    register const Quantum *restrict p;
    register ssize_t x;
    register Quantum *restrict q;
    if (status == MagickFalse)
      continue;
    p = GetCacheViewVirtualPixels(image_view, 0,
                                  y - (ssize_t)splice_geometry.height,
                                  image->columns, 1, exception);
    if ((y < 0) || (y >= (ssize_t)splice_image->rows))
      continue;
    q = QueueCacheViewAuthenticPixels(splice_view, 0, y, splice_image->columns,
                                      1, exception);
    if ((p == (const Quantum *)NULL) || (q == (Quantum *)NULL)) {
      status = MagickFalse;
      continue;
    }
    for (x = 0; x < splice_geometry.x; x++) {
      register ssize_t i;
      if (GetPixelReadMask(image, q) == 0) {
        SetPixelBackgoundColor(splice_image, q);
        p += GetPixelChannels(image);
        q += GetPixelChannels(splice_image);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(image); i++) {
        PixelChannel channel = GetPixelChannelChannel(image, i);
        PixelTrait traits = GetPixelChannelTraits(image, channel);
        PixelTrait splice_traits = GetPixelChannelTraits(splice_image, channel);
        if ((traits == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, channel, p[i], q);
      }
      SetPixelRed(splice_image, GetPixelRed(image, p), q);
      SetPixelGreen(splice_image, GetPixelGreen(image, p), q);
      SetPixelBlue(splice_image, GetPixelBlue(image, p), q);
      SetPixelAlpha(splice_image, GetPixelAlpha(image, p), q);
      p += GetPixelChannels(image);
      q += GetPixelChannels(splice_image);
    }
    for (; x < (ssize_t)(splice_geometry.x + splice_geometry.width); x++)
      q += GetPixelChannels(splice_image);
    for (; x < (ssize_t)splice_image->columns; x++) {
      register ssize_t i;
      if (GetPixelReadMask(image, q) == 0) {
        SetPixelBackgoundColor(splice_image, q);
        p += GetPixelChannels(image);
        q += GetPixelChannels(splice_image);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(image); i++) {
        PixelChannel channel = GetPixelChannelChannel(image, i);
        PixelTrait traits = GetPixelChannelTraits(image, channel);
        PixelTrait splice_traits = GetPixelChannelTraits(splice_image, channel);
        if ((traits == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, channel, p[i], q);
      }
      SetPixelRed(splice_image, GetPixelRed(image, p), q);
      SetPixelGreen(splice_image, GetPixelGreen(image, p), q);
      SetPixelBlue(splice_image, GetPixelBlue(image, p), q);
      SetPixelAlpha(splice_image, GetPixelAlpha(image, p), q);
      p += GetPixelChannels(image);
      q += GetPixelChannels(splice_image);
    }
    if (SyncCacheViewAuthenticPixels(splice_view, exception) == MagickFalse)
      status = MagickFalse;
    if (image->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif proceed =
          SetImageProgress(image, SpliceImageTag, progress + +,
                           splice_image - > rows);
      if (proceed == MagickFalse)
        status = MagickFalse;
    }
    y++;
  }
  splice_view = DestroyCacheView(splice_view);
  image_view = DestroyCacheView(image_view);
  if (status == MagickFalse)
    splice_image = DestroyImage(splice_image);
  return (splice_image);
}