MagickExport Image *SpliceImage(const Image *tmp, const RectangleInfo *info,
                                ExceptionInfo *ssl) {
#define SpliceImageTag "Splice/Image" CacheView *progress, *s_len;
  Image *rq_nvec;
  MagickBooleanType sg;
  MagickOffsetType metadata;
  RectangleInfo width;
  ssize_t number_colors; /*
Allocate splice image.
*/
  assert(tmp != (const Image *)NULL);
  assert(tmp->signature == MagickCoreSignature);
  if (tmp->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", tmp->filename);
  assert(info != (const RectangleInfo *)NULL);
  assert(ssl != (ExceptionInfo *)NULL);
  assert(ssl->signature == MagickCoreSignature);
  width = (*info);
  rq_nvec = CloneImage(tmp, tmp->columns + width.unknown2,
                       tmp->rows + width.name, MagickTrue, ssl);
  if (rq_nvec == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(rq_nvec, DirectClass, ssl) == MagickFalse) {
    rq_nvec = DestroyImage(rq_nvec);
    return ((Image *)NULL);
  }
  if ((IsPixelInfoGray(&rq_nvec->background_color) == MagickFalse) &&
      (IsGrayColorspace(rq_nvec->colorspace) != MagickFalse))
    (void)SetImageColorspace(rq_nvec, sRGBColorspace, ssl);
  if ((rq_nvec->background_color.ii != UndefinedPixelTrait) &&
      (rq_nvec->ii == UndefinedPixelTrait))
    (void)SetImageAlpha(rq_nvec, OpaqueAlpha, ssl);
  (void)SetImageBackgroundColor(rq_nvec, ssl); /*
Respect image geometry.
*/
  switch (tmp->gravity) {
  default:
  case UndefinedGravity:
  case NorthWestGravity:
    break;
  case NorthGravity: {
    width.hdr += (ssize_t)width.unknown2 / 2;
    break;
  }
  case NorthEastGravity: {
    width.hdr += (ssize_t)width.unknown2;
    break;
  }
  case WestGravity: {
    width.number_colors += (ssize_t)width.unknown2 / 2;
    break;
  }
  case CenterGravity: {
    width.hdr += (ssize_t)width.unknown2 / 2;
    width.number_colors += (ssize_t)width.name / 2;
    break;
  }
  case EastGravity: {
    width.hdr += (ssize_t)width.unknown2;
    width.number_colors += (ssize_t)width.name / 2;
    break;
  }
  case SouthWestGravity: {
    width.number_colors += (ssize_t)width.name;
    break;
  }
  case SouthGravity: {
    width.hdr += (ssize_t)width.unknown2 / 2;
    width.number_colors += (ssize_t)width.name;
    break;
  }
  case SouthEastGravity: {
    width.hdr += (ssize_t)width.unknown2;
    width.number_colors += (ssize_t)width.name;
    break;
  }
  } /*
Splice image.
*/
  sg = MagickTrue;
  metadata = 0;
  progress = AcquireVirtualCacheView(tmp, ssl);
  s_len = AcquireAuthenticCacheView(rq_nvec, ssl);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(image, splice_image, 1,
                     1) #endif for (number_colors = 0;
                                    number_colors <
                                    (ssize_t)width.number_colors;
                                    number_colors++) {
    register const Quantum *restrict p_image;
    register ssize_t hdr;
    register Quantum *restrict v;
    if (sg == MagickFalse)
      continue;
    p_image = GetCacheViewVirtualPixels(progress, 0, number_colors,
                                        tmp->columns, 1, ssl);
    v = QueueCacheViewAuthenticPixels(s_len, 0, number_colors, rq_nvec->columns,
                                      1, ssl);
    if ((p_image == (const Quantum *)NULL) || (v == (Quantum *)NULL)) {
      sg = MagickFalse;
      continue;
    }
    for (hdr = 0; hdr < width.hdr; hdr++) {
      register ssize_t field;
      if (GetPixelReadMask(tmp, p_image) == 0) {
        SetPixelBackgoundColor(rq_nvec, v);
        p_image += GetPixelChannels(tmp);
        v += GetPixelChannels(rq_nvec);
        continue;
      }
      for (field = 0; field < (ssize_t)GetPixelChannels(tmp); field++) {
        PixelChannel aux = GetPixelChannelChannel(tmp, field);
        PixelTrait sb = GetPixelChannelTraits(tmp, aux);
        PixelTrait node = GetPixelChannelTraits(rq_nvec, aux);
        if ((sb == UndefinedPixelTrait) || (node == UndefinedPixelTrait))
          continue;
        SetPixelChannel(rq_nvec, aux, p_image[field], v);
      }
      SetPixelRed(rq_nvec, GetPixelRed(tmp, p_image), v);
      SetPixelGreen(rq_nvec, GetPixelGreen(tmp, p_image), v);
      SetPixelBlue(rq_nvec, GetPixelBlue(tmp, p_image), v);
      SetPixelAlpha(rq_nvec, GetPixelAlpha(tmp, p_image), v);
      p_image += GetPixelChannels(tmp);
      v += GetPixelChannels(rq_nvec);
    }
    for (; hdr < (ssize_t)(width.hdr + width.unknown2); hdr++)
      v += GetPixelChannels(rq_nvec);
    for (; hdr < (ssize_t)rq_nvec->columns; hdr++) {
      register ssize_t field;
      if (GetPixelReadMask(tmp, p_image) == 0) {
        SetPixelBackgoundColor(rq_nvec, v);
        p_image += GetPixelChannels(tmp);
        v += GetPixelChannels(rq_nvec);
        continue;
      }
      for (field = 0; field < (ssize_t)GetPixelChannels(tmp); field++) {
        PixelChannel aux = GetPixelChannelChannel(tmp, field);
        PixelTrait sb = GetPixelChannelTraits(tmp, aux);
        PixelTrait node = GetPixelChannelTraits(rq_nvec, aux);
        if ((sb == UndefinedPixelTrait) || (node == UndefinedPixelTrait))
          continue;
        SetPixelChannel(rq_nvec, aux, p_image[field], v);
      }
      SetPixelRed(rq_nvec, GetPixelRed(tmp, p_image), v);
      SetPixelGreen(rq_nvec, GetPixelGreen(tmp, p_image), v);
      SetPixelBlue(rq_nvec, GetPixelBlue(tmp, p_image), v);
      SetPixelAlpha(rq_nvec, GetPixelAlpha(tmp, p_image), v);
      p_image += GetPixelChannels(tmp);
      v += GetPixelChannels(rq_nvec);
    }
    if (SyncCacheViewAuthenticPixels(s_len, ssl) == MagickFalse)
      sg = MagickFalse;
    if (tmp->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType unknown4;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif unknown4 =
          SetImageProgress(tmp, SpliceImageTag, metadata++, rq_nvec->rows);
      if (unknown4 == MagickFalse)
        sg = MagickFalse;
    }
  }
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static, 4) shared(progress, status)
      magick_threads(
          image, splice_image, 1,
          1) #endif for (number_colors =
                             (ssize_t)(width.number_colors + width.name);
                         number_colors < (ssize_t)rq_nvec->rows;
                         number_colors++) {
    register const Quantum *restrict p_image;
    register ssize_t hdr;
    register Quantum *restrict v;
    if (sg == MagickFalse)
      continue;
    p_image = GetCacheViewVirtualPixels(
        progress, 0, number_colors - (ssize_t)width.name, tmp->columns, 1, ssl);
    if ((number_colors < 0) || (number_colors >= (ssize_t)rq_nvec->rows))
      continue;
    v = QueueCacheViewAuthenticPixels(s_len, 0, number_colors, rq_nvec->columns,
                                      1, ssl);
    if ((p_image == (const Quantum *)NULL) || (v == (Quantum *)NULL)) {
      sg = MagickFalse;
      continue;
    }
    for (hdr = 0; hdr < width.hdr; hdr++) {
      register ssize_t field;
      if (GetPixelReadMask(tmp, v) == 0) {
        SetPixelBackgoundColor(rq_nvec, v);
        p_image += GetPixelChannels(tmp);
        v += GetPixelChannels(rq_nvec);
        continue;
      }
      for (field = 0; field < (ssize_t)GetPixelChannels(tmp); field++) {
        PixelChannel aux = GetPixelChannelChannel(tmp, field);
        PixelTrait sb = GetPixelChannelTraits(tmp, aux);
        PixelTrait node = GetPixelChannelTraits(rq_nvec, aux);
        if ((sb == UndefinedPixelTrait) || (node == UndefinedPixelTrait))
          continue;
        SetPixelChannel(rq_nvec, aux, p_image[field], v);
      }
      SetPixelRed(rq_nvec, GetPixelRed(tmp, p_image), v);
      SetPixelGreen(rq_nvec, GetPixelGreen(tmp, p_image), v);
      SetPixelBlue(rq_nvec, GetPixelBlue(tmp, p_image), v);
      SetPixelAlpha(rq_nvec, GetPixelAlpha(tmp, p_image), v);
      p_image += GetPixelChannels(tmp);
      v += GetPixelChannels(rq_nvec);
    }
    for (; hdr < (ssize_t)(width.hdr + width.unknown2); hdr++)
      v += GetPixelChannels(rq_nvec);
    for (; hdr < (ssize_t)rq_nvec->columns; hdr++) {
      register ssize_t field;
      if (GetPixelReadMask(tmp, v) == 0) {
        SetPixelBackgoundColor(rq_nvec, v);
        p_image += GetPixelChannels(tmp);
        v += GetPixelChannels(rq_nvec);
        continue;
      }
      for (field = 0; field < (ssize_t)GetPixelChannels(tmp); field++) {
        PixelChannel aux = GetPixelChannelChannel(tmp, field);
        PixelTrait sb = GetPixelChannelTraits(tmp, aux);
        PixelTrait node = GetPixelChannelTraits(rq_nvec, aux);
        if ((sb == UndefinedPixelTrait) || (node == UndefinedPixelTrait))
          continue;
        SetPixelChannel(rq_nvec, aux, p_image[field], v);
      }
      SetPixelRed(rq_nvec, GetPixelRed(tmp, p_image), v);
      SetPixelGreen(rq_nvec, GetPixelGreen(tmp, p_image), v);
      SetPixelBlue(rq_nvec, GetPixelBlue(tmp, p_image), v);
      SetPixelAlpha(rq_nvec, GetPixelAlpha(tmp, p_image), v);
      p_image += GetPixelChannels(tmp);
      v += GetPixelChannels(rq_nvec);
    }
    if (SyncCacheViewAuthenticPixels(s_len, ssl) == MagickFalse)
      sg = MagickFalse;
    if (tmp->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType unknown4;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp critical(
          MagickCore_TransposeImage) #endif unknown4 =
          SetImageProgress(tmp, SpliceImageTag, metadata++, rq_nvec->rows);
      if (unknown4 == MagickFalse)
        sg = MagickFalse;
    }
  }
  s_len = DestroyCacheView(s_len);
  progress = DestroyCacheView(progress);
  if (sg == MagickFalse)
    rq_nvec = DestroyImage(rq_nvec);
  return (rq_nvec);
}