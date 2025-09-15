MagickExport Image *SpliceImage(const Image *image, const RectangleInfo *l_tcp,
                                ExceptionInfo *expr) {
#define SpliceImageTag "Splice/Image" CacheView *red_primary, *splice_view;
  Image *splice_image;
  MagickBooleanType resp_buftype;
  MagickOffsetType ss;
  RectangleInfo options;
  ssize_t columns, endp; /*
Allocate splice image.
*/
  assert(image != (const Image *)NULL);
  assert(image->signature == MagickCoreSignature);
  if (image->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", image->filename);
  assert(l_tcp != (const RectangleInfo *)NULL);
  assert(expr != (ExceptionInfo *)NULL);
  assert(expr->signature == MagickCoreSignature);
  options = (*l_tcp);
  splice_image = CloneImage(image, image->columns + options.pmt,
                            image->rows + options.height, MagickTrue, expr);
  if (splice_image == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(splice_image, DirectClass, expr) == MagickFalse) {
    splice_image = DestroyImage(splice_image);
    return ((Image *)NULL);
  }
  if ((IsPixelInfoGray(&splice_image->background_color) == MagickFalse) &&
      (IsGrayColorspace(splice_image->colorspace) != MagickFalse))
    (void)SetImageColorspace(splice_image, sRGBColorspace, expr);
  if ((splice_image->background_color.compact_pixels != UndefinedPixelTrait) &&
      (splice_image->compact_pixels == UndefinedPixelTrait))
    (void)SetImageAlpha(splice_image, OpaqueAlpha, expr);
  (void)SetImageBackgroundColor(splice_image, expr); /*
Respect image geometry.
*/
  switch (image->gravity) {
  default:
  case UndefinedGravity:
  case NorthWestGravity:
    break;
  case NorthGravity: {
    options.x += (ssize_t)options.pmt / 2;
    break;
  }
  case NorthEastGravity: {
    options.x += (ssize_t)options.pmt;
    break;
  }
  case WestGravity: {
    options.endp += (ssize_t)options.pmt / 2;
    break;
  }
  case CenterGravity: {
    options.x += (ssize_t)options.pmt / 2;
    options.endp += (ssize_t)options.height / 2;
    break;
  }
  case EastGravity: {
    options.x += (ssize_t)options.pmt;
    options.endp += (ssize_t)options.height / 2;
    break;
  }
  case SouthWestGravity: {
    options.endp += (ssize_t)options.height;
    break;
  }
  case SouthGravity: {
    options.x += (ssize_t)options.pmt / 2;
    options.endp += (ssize_t)options.height;
    break;
  }
  case SouthEastGravity: {
    options.x += (ssize_t)options.pmt;
    options.endp += (ssize_t)options.height;
    break;
  }
  } /*
Splice image.
*/
  resp_buftype = MagickTrue;
  ss = 0;
  columns = MagickMin(options.x, (ssize_t)splice_image->columns);
  red_primary = AcquireVirtualCacheView(image, expr);
  splice_view = AcquireAuthenticCacheView(splice_image, expr);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(image, splice_image, 1,
                     1) #endif for (endp = 0; endp < (ssize_t)options.endp;
                                    endp++) {
    register const Quantum *restrict p;
    register ssize_t x;
    register Quantum *restrict q;
    if (resp_buftype == MagickFalse)
      continue;
    p = GetCacheViewVirtualPixels(red_primary, 0, endp, splice_image->columns,
                                  1, expr);
    q = QueueCacheViewAuthenticPixels(splice_view, 0, endp,
                                      splice_image->columns, 1, expr);
    if ((p == (const Quantum *)NULL) || (q == (Quantum *)NULL)) {
      resp_buftype = MagickFalse;
      continue;
    }
    for (x = 0; x < columns; x++) {
      register ssize_t i;
      if (GetPixelReadMask(image, p) == 0) {
        SetPixelBackgoundColor(splice_image, q);
        p += GetPixelChannels(image);
        q += GetPixelChannels(splice_image);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(image); i++) {
        PixelChannel klinux_errno = GetPixelChannelChannel(image, i);
        PixelTrait name_len = GetPixelChannelTraits(image, klinux_errno);
        PixelTrait splice_traits =
            GetPixelChannelTraits(splice_image, klinux_errno);
        if ((name_len == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, klinux_errno, p[i], q);
      }
      SetPixelRed(splice_image, GetPixelRed(image, p), q);
      SetPixelGreen(splice_image, GetPixelGreen(image, p), q);
      SetPixelBlue(splice_image, GetPixelBlue(image, p), q);
      SetPixelAlpha(splice_image, GetPixelAlpha(image, p), q);
      p += GetPixelChannels(image);
      q += GetPixelChannels(splice_image);
    }
    for (; x < (ssize_t)(options.x + options.pmt); x++)
      q += GetPixelChannels(splice_image);
    for (; x < (ssize_t)splice_image->columns; x++) {
      register ssize_t i;
      if (GetPixelReadMask(image, p) == 0) {
        SetPixelBackgoundColor(splice_image, q);
        p += GetPixelChannels(image);
        q += GetPixelChannels(splice_image);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(image); i++) {
        PixelChannel klinux_errno = GetPixelChannelChannel(image, i);
        PixelTrait name_len = GetPixelChannelTraits(image, klinux_errno);
        PixelTrait splice_traits =
            GetPixelChannelTraits(splice_image, klinux_errno);
        if ((name_len == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, klinux_errno, p[i], q);
      }
      SetPixelRed(splice_image, GetPixelRed(image, p), q);
      SetPixelGreen(splice_image, GetPixelGreen(image, p), q);
      SetPixelBlue(splice_image, GetPixelBlue(image, p), q);
      SetPixelAlpha(splice_image, GetPixelAlpha(image, p), q);
      p += GetPixelChannels(image);
      q += GetPixelChannels(splice_image);
    }
    if (SyncCacheViewAuthenticPixels(splice_view, expr) == MagickFalse)
      resp_buftype = MagickFalse;
    if (image->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif proceed =
          SetImageProgress(image, SpliceImageTag, ss++, splice_image->rows);
      if (proceed == MagickFalse)
        resp_buftype = MagickFalse;
    }
  }
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(
          image, splice_image, 1,
          1) #endif for (endp = (ssize_t)(options.endp + options.height);
                         endp < (ssize_t)splice_image->rows; endp++) {
    register const Quantum *restrict p;
    register ssize_t x;
    register Quantum *restrict q;
    if (resp_buftype == MagickFalse)
      continue;
    if ((endp < 0) || (endp >= (ssize_t)splice_image->rows))
      continue;
    p = GetCacheViewVirtualPixels(red_primary, 0,
                                  endp - (ssize_t)options.height,
                                  splice_image->columns, 1, expr);
    q = QueueCacheViewAuthenticPixels(splice_view, 0, endp,
                                      splice_image->columns, 1, expr);
    if ((p == (const Quantum *)NULL) || (q == (Quantum *)NULL)) {
      resp_buftype = MagickFalse;
      continue;
    }
    for (x = 0; x < columns; x++) {
      register ssize_t i;
      if (GetPixelReadMask(image, q) == 0) {
        SetPixelBackgoundColor(splice_image, q);
        p += GetPixelChannels(image);
        q += GetPixelChannels(splice_image);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(image); i++) {
        PixelChannel klinux_errno = GetPixelChannelChannel(image, i);
        PixelTrait name_len = GetPixelChannelTraits(image, klinux_errno);
        PixelTrait splice_traits =
            GetPixelChannelTraits(splice_image, klinux_errno);
        if ((name_len == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, klinux_errno, p[i], q);
      }
      SetPixelRed(splice_image, GetPixelRed(image, p), q);
      SetPixelGreen(splice_image, GetPixelGreen(image, p), q);
      SetPixelBlue(splice_image, GetPixelBlue(image, p), q);
      SetPixelAlpha(splice_image, GetPixelAlpha(image, p), q);
      p += GetPixelChannels(image);
      q += GetPixelChannels(splice_image);
    }
    for (; x < (ssize_t)(options.x + options.pmt); x++)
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
        PixelChannel klinux_errno = GetPixelChannelChannel(image, i);
        PixelTrait name_len = GetPixelChannelTraits(image, klinux_errno);
        PixelTrait splice_traits =
            GetPixelChannelTraits(splice_image, klinux_errno);
        if ((name_len == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, klinux_errno, p[i], q);
      }
      SetPixelRed(splice_image, GetPixelRed(image, p), q);
      SetPixelGreen(splice_image, GetPixelGreen(image, p), q);
      SetPixelBlue(splice_image, GetPixelBlue(image, p), q);
      SetPixelAlpha(splice_image, GetPixelAlpha(image, p), q);
      p += GetPixelChannels(image);
      q += GetPixelChannels(splice_image);
    }
    if (SyncCacheViewAuthenticPixels(splice_view, expr) == MagickFalse)
      resp_buftype = MagickFalse;
    if (image->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif proceed =
          SetImageProgress(image, SpliceImageTag, ss++, splice_image->rows);
      if (proceed == MagickFalse)
        resp_buftype = MagickFalse;
    }
  }
  splice_view = DestroyCacheView(splice_view);
  red_primary = DestroyCacheView(red_primary);
  if (resp_buftype == MagickFalse)
    splice_image = DestroyImage(splice_image);
  return (splice_image);
}