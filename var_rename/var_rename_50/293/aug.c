MagickExport Image *SpliceImage(const Image *passwd,
                                const RectangleInfo *geometry,
                                ExceptionInfo *user) {
#define SpliceImageTag "Splice/Image" CacheView *status, *splice_view;
  Image *z;
  MagickBooleanType status;
  MagickOffsetType opt;
  RectangleInfo str;
  ssize_t y; /*
Allocate splice image.
*/
  assert(passwd != (const Image *)NULL);
  assert(passwd->signature == MagickCoreSignature);
  if (passwd->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", passwd->filename);
  assert(geometry != (const RectangleInfo *)NULL);
  assert(user != (ExceptionInfo *)NULL);
  assert(user->signature == MagickCoreSignature);
  str = (*geometry);
  z = CloneImage(passwd, passwd->columns + str.width, passwd->rows + str.height,
                 MagickTrue, user);
  if (z == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(z, DirectClass, user) == MagickFalse) {
    z = DestroyImage(z);
    return ((Image *)NULL);
  }
  if ((IsPixelInfoGray(&z->background_color) == MagickFalse) &&
      (IsGrayColorspace(z->colorspace) != MagickFalse))
    (void)SetImageColorspace(z, sRGBColorspace, user);
  if ((z->background_color.next_in != UndefinedPixelTrait) &&
      (z->next_in == UndefinedPixelTrait))
    (void)SetImageAlpha(z, OpaqueAlpha, user);
  (void)SetImageBackgroundColor(z, user); /*
Respect image geometry.
*/
  switch (passwd->gravity) {
  default:
  case UndefinedGravity:
  case NorthWestGravity:
    break;
  case NorthGravity: {
    str.x += (ssize_t)str.width / 2;
    break;
  }
  case NorthEastGravity: {
    str.x += (ssize_t)str.width;
    break;
  }
  case WestGravity: {
    str.y += (ssize_t)str.width / 2;
    break;
  }
  case CenterGravity: {
    str.x += (ssize_t)str.width / 2;
    str.y += (ssize_t)str.height / 2;
    break;
  }
  case EastGravity: {
    str.x += (ssize_t)str.width;
    str.y += (ssize_t)str.height / 2;
    break;
  }
  case SouthWestGravity: {
    str.y += (ssize_t)str.height;
    break;
  }
  case SouthGravity: {
    str.x += (ssize_t)str.width / 2;
    str.y += (ssize_t)str.height;
    break;
  }
  case SouthEastGravity: {
    str.x += (ssize_t)str.width;
    str.y += (ssize_t)str.height;
    break;
  }
  } /*
Splice image.
*/
  status = MagickTrue;
  opt = 0;
  status = AcquireVirtualCacheView(passwd, user);
  splice_view = AcquireAuthenticCacheView(z, user);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(image, splice_image, 1,
                     1) #endif for (y = 0; y < (ssize_t)str.y; y++) {
    register const Quantum *restrict reg;
    register ssize_t x;
    register Quantum *restrict q;
    if (status == MagickFalse)
      continue;
    reg = GetCacheViewVirtualPixels(status, 0, y, passwd->columns, 1, user);
    q = QueueCacheViewAuthenticPixels(splice_view, 0, y, z->columns, 1, user);
    if ((reg == (const Quantum *)NULL) || (q == (Quantum *)NULL)) {
      status = MagickFalse;
      continue;
    }
    for (x = 0; x < str.x; x++) {
      register ssize_t i;
      if (GetPixelReadMask(passwd, reg) == 0) {
        SetPixelBackgoundColor(z, q);
        reg += GetPixelChannels(passwd);
        q += GetPixelChannels(z);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(passwd); i++) {
        PixelChannel rm = GetPixelChannelChannel(passwd, i);
        PixelTrait version_number = GetPixelChannelTraits(passwd, rm);
        PixelTrait splice_traits = GetPixelChannelTraits(z, rm);
        if ((version_number == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(z, rm, reg[i], q);
      }
      SetPixelRed(z, GetPixelRed(passwd, reg), q);
      SetPixelGreen(z, GetPixelGreen(passwd, reg), q);
      SetPixelBlue(z, GetPixelBlue(passwd, reg), q);
      SetPixelAlpha(z, GetPixelAlpha(passwd, reg), q);
      reg += GetPixelChannels(passwd);
      q += GetPixelChannels(z);
    }
    for (; x < (ssize_t)(str.x + str.width); x++)
      q += GetPixelChannels(z);
    for (; x < (ssize_t)z->columns; x++) {
      register ssize_t i;
      if (GetPixelReadMask(passwd, reg) == 0) {
        SetPixelBackgoundColor(z, q);
        reg += GetPixelChannels(passwd);
        q += GetPixelChannels(z);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(passwd); i++) {
        PixelChannel rm = GetPixelChannelChannel(passwd, i);
        PixelTrait version_number = GetPixelChannelTraits(passwd, rm);
        PixelTrait splice_traits = GetPixelChannelTraits(z, rm);
        if ((version_number == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(z, rm, reg[i], q);
      }
      SetPixelRed(z, GetPixelRed(passwd, reg), q);
      SetPixelGreen(z, GetPixelGreen(passwd, reg), q);
      SetPixelBlue(z, GetPixelBlue(passwd, reg), q);
      SetPixelAlpha(z, GetPixelAlpha(passwd, reg), q);
      reg += GetPixelChannels(passwd);
      q += GetPixelChannels(z);
    }
    if (SyncCacheViewAuthenticPixels(splice_view, user) == MagickFalse)
      status = MagickFalse;
    if (passwd->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType x1;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif x1 =
          SetImageProgress(passwd, SpliceImageTag, opt++, z->rows);
      if (x1 == MagickFalse)
        status = MagickFalse;
    }
  }
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(image, splice_image, 1,
                     1) #endif for (y = (ssize_t)(str.y + str.height);
                                    y < (ssize_t)z->rows; y++) {
    register const Quantum *restrict reg;
    register ssize_t x;
    register Quantum *restrict q;
    if (status == MagickFalse)
      continue;
    reg = GetCacheViewVirtualPixels(status, 0, y - (ssize_t)str.height,
                                    passwd->columns, 1, user);
    if ((y < 0) || (y >= (ssize_t)z->rows))
      continue;
    q = QueueCacheViewAuthenticPixels(splice_view, 0, y, z->columns, 1, user);
    if ((reg == (const Quantum *)NULL) || (q == (Quantum *)NULL)) {
      status = MagickFalse;
      continue;
    }
    for (x = 0; x < str.x; x++) {
      register ssize_t i;
      if (GetPixelReadMask(passwd, q) == 0) {
        SetPixelBackgoundColor(z, q);
        reg += GetPixelChannels(passwd);
        q += GetPixelChannels(z);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(passwd); i++) {
        PixelChannel rm = GetPixelChannelChannel(passwd, i);
        PixelTrait version_number = GetPixelChannelTraits(passwd, rm);
        PixelTrait splice_traits = GetPixelChannelTraits(z, rm);
        if ((version_number == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(z, rm, reg[i], q);
      }
      SetPixelRed(z, GetPixelRed(passwd, reg), q);
      SetPixelGreen(z, GetPixelGreen(passwd, reg), q);
      SetPixelBlue(z, GetPixelBlue(passwd, reg), q);
      SetPixelAlpha(z, GetPixelAlpha(passwd, reg), q);
      reg += GetPixelChannels(passwd);
      q += GetPixelChannels(z);
    }
    for (; x < (ssize_t)(str.x + str.width); x++)
      q += GetPixelChannels(z);
    for (; x < (ssize_t)z->columns; x++) {
      register ssize_t i;
      if (GetPixelReadMask(passwd, q) == 0) {
        SetPixelBackgoundColor(z, q);
        reg += GetPixelChannels(passwd);
        q += GetPixelChannels(z);
        continue;
      }
      for (i = 0; i < (ssize_t)GetPixelChannels(passwd); i++) {
        PixelChannel rm = GetPixelChannelChannel(passwd, i);
        PixelTrait version_number = GetPixelChannelTraits(passwd, rm);
        PixelTrait splice_traits = GetPixelChannelTraits(z, rm);
        if ((version_number == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(z, rm, reg[i], q);
      }
      SetPixelRed(z, GetPixelRed(passwd, reg), q);
      SetPixelGreen(z, GetPixelGreen(passwd, reg), q);
      SetPixelBlue(z, GetPixelBlue(passwd, reg), q);
      SetPixelAlpha(z, GetPixelAlpha(passwd, reg), q);
      reg += GetPixelChannels(passwd);
      q += GetPixelChannels(z);
    }
    if (SyncCacheViewAuthenticPixels(splice_view, user) == MagickFalse)
      status = MagickFalse;
    if (passwd->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType x1;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif x1 =
          SetImageProgress(passwd, SpliceImageTag, opt++, z->rows);
      if (x1 == MagickFalse)
        status = MagickFalse;
    }
  }
  splice_view = DestroyCacheView(splice_view);
  status = DestroyCacheView(status);
  if (status == MagickFalse)
    z = DestroyImage(z);
  return (z);
}