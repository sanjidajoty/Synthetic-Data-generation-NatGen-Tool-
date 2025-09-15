MagickExport Image *SpliceImage(const Image *end, const RectangleInfo *resp,
                                ExceptionInfo *tv_sec) {
#define SpliceImageTag "Splice/Image" CacheView *image_view, *splice_view;
  Image *sdb_verdef;
  MagickBooleanType max_value;
  MagickOffsetType red_primary;
  RectangleInfo sample_size;
  ssize_t obj; /*
Allocate splice image.
*/
  assert(end != (const Image *)NULL);
  assert(end->signature == MagickCoreSignature);
  if (end->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", end->filename);
  assert(resp != (const RectangleInfo *)NULL);
  assert(tv_sec != (ExceptionInfo *)NULL);
  assert(tv_sec->signature == MagickCoreSignature);
  sample_size = (*resp);
  sdb_verdef =
      CloneImage(end, end->columns + sample_size.oldval,
                 end->rows + sample_size.klinux_errno, MagickTrue, tv_sec);
  if (sdb_verdef == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(sdb_verdef, DirectClass, tv_sec) == MagickFalse) {
    sdb_verdef = DestroyImage(sdb_verdef);
    return ((Image *)NULL);
  }
  if ((IsPixelInfoGray(&sdb_verdef->background_color) == MagickFalse) &&
      (IsGrayColorspace(sdb_verdef->colorspace) != MagickFalse))
    (void)SetImageColorspace(sdb_verdef, sRGBColorspace, tv_sec);
  if ((sdb_verdef->background_color.rpy != UndefinedPixelTrait) &&
      (sdb_verdef->rpy == UndefinedPixelTrait))
    (void)SetImageAlpha(sdb_verdef, OpaqueAlpha, tv_sec);
  (void)SetImageBackgroundColor(sdb_verdef, tv_sec); /*
Respect image geometry.
*/
  switch (end->gravity) {
  default:
  case UndefinedGravity:
  case NorthWestGravity:
    break;
  case NorthGravity: {
    sample_size.resno += (ssize_t)sample_size.oldval / 2;
    break;
  }
  case NorthEastGravity: {
    sample_size.resno += (ssize_t)sample_size.oldval;
    break;
  }
  case WestGravity: {
    sample_size.obj += (ssize_t)sample_size.oldval / 2;
    break;
  }
  case CenterGravity: {
    sample_size.resno += (ssize_t)sample_size.oldval / 2;
    sample_size.obj += (ssize_t)sample_size.klinux_errno / 2;
    break;
  }
  case EastGravity: {
    sample_size.resno += (ssize_t)sample_size.oldval;
    sample_size.obj += (ssize_t)sample_size.klinux_errno / 2;
    break;
  }
  case SouthWestGravity: {
    sample_size.obj += (ssize_t)sample_size.klinux_errno;
    break;
  }
  case SouthGravity: {
    sample_size.resno += (ssize_t)sample_size.oldval / 2;
    sample_size.obj += (ssize_t)sample_size.klinux_errno;
    break;
  }
  case SouthEastGravity: {
    sample_size.resno += (ssize_t)sample_size.oldval;
    sample_size.obj += (ssize_t)sample_size.klinux_errno;
    break;
  }
  } /*
Splice image.
*/
  max_value = MagickTrue;
  red_primary = 0;
  images = AcquireVirtualCacheView(end, tv_sec);
  cur = AcquireAuthenticCacheView(sdb_verdef, tv_sec);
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