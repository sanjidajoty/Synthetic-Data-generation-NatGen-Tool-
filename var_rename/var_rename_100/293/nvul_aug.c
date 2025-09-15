MagickExport Image *SpliceImage(const Image *sym_count,
                                const RectangleInfo *channels,
                                ExceptionInfo *j) {
#define SpliceImageTag "Splice/Image" CacheView *version_number, *data;
  Image *pmt;
  MagickBooleanType ii;
  MagickOffsetType map;
  RectangleInfo compression;
  ssize_t offsets, pchg; /*
Allocate splice image.
*/
  assert(sym_count != (const Image *)NULL);
  assert(sym_count->signature == MagickCoreSignature);
  if (sym_count->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         sym_count->filename);
  assert(channels != (const RectangleInfo *)NULL);
  assert(j != (ExceptionInfo *)NULL);
  assert(j->signature == MagickCoreSignature);
  compression = (*channels);
  pmt =
      CloneImage(sym_count, sym_count->offsets + compression.compno,
                 sym_count->rows + compression.magick_restrict, MagickTrue, j);
  if (pmt == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(pmt, DirectClass, j) == MagickFalse) {
    pmt = DestroyImage(pmt);
    return ((Image *)NULL);
  }
  if ((IsPixelInfoGray(&pmt->background_color) == MagickFalse) &&
      (IsGrayColorspace(pmt->colorspace) != MagickFalse))
    (void)SetImageColorspace(pmt, sRGBColorspace, j);
  if ((pmt->background_color.method != UndefinedPixelTrait) &&
      (pmt->method == UndefinedPixelTrait))
    (void)SetImageAlpha(pmt, OpaqueAlpha, j);
  (void)SetImageBackgroundColor(pmt, j); /*
Respect image geometry.
*/
  switch (sym_count->gravity) {
  default:
  case UndefinedGravity:
  case NorthWestGravity:
    break;
  case NorthGravity: {
    compression.mm += (ssize_t)compression.compno / 2;
    break;
  }
  case NorthEastGravity: {
    compression.mm += (ssize_t)compression.compno;
    break;
  }
  case WestGravity: {
    compression.pchg += (ssize_t)compression.compno / 2;
    break;
  }
  case CenterGravity: {
    compression.mm += (ssize_t)compression.compno / 2;
    compression.pchg += (ssize_t)compression.magick_restrict / 2;
    break;
  }
  case EastGravity: {
    compression.mm += (ssize_t)compression.compno;
    compression.pchg += (ssize_t)compression.magick_restrict / 2;
    break;
  }
  case SouthWestGravity: {
    compression.pchg += (ssize_t)compression.magick_restrict;
    break;
  }
  case SouthGravity: {
    compression.mm += (ssize_t)compression.compno / 2;
    compression.pchg += (ssize_t)compression.magick_restrict;
    break;
  }
  case SouthEastGravity: {
    compression.mm += (ssize_t)compression.compno;
    compression.pchg += (ssize_t)compression.magick_restrict;
    break;
  }
  } /*
Splice image.
*/
  ii = MagickTrue;
  map = 0;
  offsets = MagickMin(compression.mm, (ssize_t)pmt->offsets);
  version_number = AcquireVirtualCacheView(sym_count, j);
  data = AcquireAuthenticCacheView(pmt, j);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(image, splice_image, 1,
                     1) #endif for (pchg = 0; pchg < (ssize_t)compression.pchg;
                                    pchg++) {
    register const Quantum *restrict traits;
    register ssize_t mm;
    register Quantum *restrict p_image;
    if (ii == MagickFalse)
      continue;
    traits =
        GetCacheViewVirtualPixels(version_number, 0, pchg, pmt->offsets, 1, j);
    p_image = QueueCacheViewAuthenticPixels(data, 0, pchg, pmt->offsets, 1, j);
    if ((traits == (const Quantum *)NULL) || (p_image == (Quantum *)NULL)) {
      ii = MagickFalse;
      continue;
    }
    for (mm = 0; mm < offsets; mm++) {
      register ssize_t number_colors;
      if (GetPixelReadMask(sym_count, traits) == 0) {
        SetPixelBackgoundColor(pmt, p_image);
        traits += GetPixelChannels(sym_count);
        p_image += GetPixelChannels(pmt);
        continue;
      }
      for (number_colors = 0;
           number_colors < (ssize_t)GetPixelChannels(sym_count);
           number_colors++) {
        PixelChannel parameters =
            GetPixelChannelChannel(sym_count, number_colors);
        PixelTrait proto = GetPixelChannelTraits(sym_count, parameters);
        PixelTrait mode = GetPixelChannelTraits(pmt, parameters);
        if ((proto == UndefinedPixelTrait) || (mode == UndefinedPixelTrait))
          continue;
        SetPixelChannel(pmt, parameters, traits[number_colors], p_image);
      }
      SetPixelRed(pmt, GetPixelRed(sym_count, traits), p_image);
      SetPixelGreen(pmt, GetPixelGreen(sym_count, traits), p_image);
      SetPixelBlue(pmt, GetPixelBlue(sym_count, traits), p_image);
      SetPixelAlpha(pmt, GetPixelAlpha(sym_count, traits), p_image);
      traits += GetPixelChannels(sym_count);
      p_image += GetPixelChannels(pmt);
    }
    for (; mm < (ssize_t)(compression.mm + compression.compno); mm++)
      p_image += GetPixelChannels(pmt);
    for (; mm < (ssize_t)pmt->offsets; mm++) {
      register ssize_t number_colors;
      if (GetPixelReadMask(sym_count, traits) == 0) {
        SetPixelBackgoundColor(pmt, p_image);
        traits += GetPixelChannels(sym_count);
        p_image += GetPixelChannels(pmt);
        continue;
      }
      for (number_colors = 0;
           number_colors < (ssize_t)GetPixelChannels(sym_count);
           number_colors++) {
        PixelChannel parameters =
            GetPixelChannelChannel(sym_count, number_colors);
        PixelTrait proto = GetPixelChannelTraits(sym_count, parameters);
        PixelTrait mode = GetPixelChannelTraits(pmt, parameters);
        if ((proto == UndefinedPixelTrait) || (mode == UndefinedPixelTrait))
          continue;
        SetPixelChannel(pmt, parameters, traits[number_colors], p_image);
      }
      SetPixelRed(pmt, GetPixelRed(sym_count, traits), p_image);
      SetPixelGreen(pmt, GetPixelGreen(sym_count, traits), p_image);
      SetPixelBlue(pmt, GetPixelBlue(sym_count, traits), p_image);
      SetPixelAlpha(pmt, GetPixelAlpha(sym_count, traits), p_image);
      traits += GetPixelChannels(sym_count);
      p_image += GetPixelChannels(pmt);
    }
    if (SyncCacheViewAuthenticPixels(data, j) == MagickFalse)
      ii = MagickFalse;
    if (sym_count->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType x0;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif x0 =
          SetImageProgress(sym_count, SpliceImageTag, map++, pmt->rows);
      if (x0 == MagickFalse)
        ii = MagickFalse;
    }
  }
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(image, splice_image, 1,
                     1) #endif for (pchg =
                                        (ssize_t)(compression.pchg +
                                                  compression.magick_restrict);
                                    pchg < (ssize_t)pmt->rows; pchg++) {
    register const Quantum *restrict traits;
    register ssize_t mm;
    register Quantum *restrict p_image;
    if (ii == MagickFalse)
      continue;
    if ((pchg < 0) || (pchg >= (ssize_t)pmt->rows))
      continue;
    traits = GetCacheViewVirtualPixels(
        version_number, 0, pchg - (ssize_t)compression.magick_restrict,
        pmt->offsets, 1, j);
    p_image = QueueCacheViewAuthenticPixels(data, 0, pchg, pmt->offsets, 1, j);
    if ((traits == (const Quantum *)NULL) || (p_image == (Quantum *)NULL)) {
      ii = MagickFalse;
      continue;
    }
    for (mm = 0; mm < offsets; mm++) {
      register ssize_t number_colors;
      if (GetPixelReadMask(sym_count, p_image) == 0) {
        SetPixelBackgoundColor(pmt, p_image);
        traits += GetPixelChannels(sym_count);
        p_image += GetPixelChannels(pmt);
        continue;
      }
      for (number_colors = 0;
           number_colors < (ssize_t)GetPixelChannels(sym_count);
           number_colors++) {
        PixelChannel parameters =
            GetPixelChannelChannel(sym_count, number_colors);
        PixelTrait proto = GetPixelChannelTraits(sym_count, parameters);
        PixelTrait mode = GetPixelChannelTraits(pmt, parameters);
        if ((proto == UndefinedPixelTrait) || (mode == UndefinedPixelTrait))
          continue;
        SetPixelChannel(pmt, parameters, traits[number_colors], p_image);
      }
      SetPixelRed(pmt, GetPixelRed(sym_count, traits), p_image);
      SetPixelGreen(pmt, GetPixelGreen(sym_count, traits), p_image);
      SetPixelBlue(pmt, GetPixelBlue(sym_count, traits), p_image);
      SetPixelAlpha(pmt, GetPixelAlpha(sym_count, traits), p_image);
      traits += GetPixelChannels(sym_count);
      p_image += GetPixelChannels(pmt);
    }
    for (; mm < (ssize_t)(compression.mm + compression.compno); mm++)
      p_image += GetPixelChannels(pmt);
    for (; mm < (ssize_t)pmt->offsets; mm++) {
      register ssize_t number_colors;
      if (GetPixelReadMask(sym_count, p_image) == 0) {
        SetPixelBackgoundColor(pmt, p_image);
        traits += GetPixelChannels(sym_count);
        p_image += GetPixelChannels(pmt);
        continue;
      }
      for (number_colors = 0;
           number_colors < (ssize_t)GetPixelChannels(sym_count);
           number_colors++) {
        PixelChannel parameters =
            GetPixelChannelChannel(sym_count, number_colors);
        PixelTrait proto = GetPixelChannelTraits(sym_count, parameters);
        PixelTrait mode = GetPixelChannelTraits(pmt, parameters);
        if ((proto == UndefinedPixelTrait) || (mode == UndefinedPixelTrait))
          continue;
        SetPixelChannel(pmt, parameters, traits[number_colors], p_image);
      }
      SetPixelRed(pmt, GetPixelRed(sym_count, traits), p_image);
      SetPixelGreen(pmt, GetPixelGreen(sym_count, traits), p_image);
      SetPixelBlue(pmt, GetPixelBlue(sym_count, traits), p_image);
      SetPixelAlpha(pmt, GetPixelAlpha(sym_count, traits), p_image);
      traits += GetPixelChannels(sym_count);
      p_image += GetPixelChannels(pmt);
    }
    if (SyncCacheViewAuthenticPixels(data, j) == MagickFalse)
      ii = MagickFalse;
    if (sym_count->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType x0;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif x0 =
          SetImageProgress(sym_count, SpliceImageTag, map++, pmt->rows);
      if (x0 == MagickFalse)
        ii = MagickFalse;
    }
  }
  data = DestroyCacheView(data);
  version_number = DestroyCacheView(version_number);
  if (ii == MagickFalse)
    pmt = DestroyImage(pmt);
  return (pmt);
}