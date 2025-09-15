MagickExport Image *SpliceImage(const Image *map, const RectangleInfo *mm,
                                ExceptionInfo *unique_file) {
#define SpliceImageTag "Splice/Image" CacheView *image_view, *splice_view;
  Image *bit;
  MagickBooleanType module;
  MagickOffsetType suffix_len;
  RectangleInfo endp;
  ssize_t z, x; /*
Allocate splice image.
*/
  assert(map != (const Image *)NULL);
  assert(map->signature == MagickCoreSignature);
  if (map->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", map->filename);
  assert(mm != (const RectangleInfo *)NULL);
  assert(unique_file != (ExceptionInfo *)NULL);
  assert(unique_file->signature == MagickCoreSignature);
  endp = (*mm);
  bit = CloneImage(map, map->z + endp.e_shnum, map->rows + endp.msg, MagickTrue,
                   unique_file);
  if (bit == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(bit, DirectClass, unique_file) == MagickFalse) {
    bit = DestroyImage(bit);
    return ((Image *)NULL);
  }
  if ((IsPixelInfoGray(&bit->background_color) == MagickFalse) &&
      (IsGrayColorspace(bit->colorspace) != MagickFalse))
    (void)SetImageColorspace(bit, sRGBColorspace, unique_file);
  if ((bit->background_color.nbytes != UndefinedPixelTrait) &&
      (bit->nbytes == UndefinedPixelTrait))
    (void)SetImageAlpha(bit, OpaqueAlpha, unique_file);
  (void)SetImageBackgroundColor(bit, unique_file); /*
Respect image geometry.
*/
  switch (map->gravity) {
  default:
  case UndefinedGravity:
  case NorthWestGravity:
    break;
  case NorthGravity: {
    endp.stride += (ssize_t)endp.e_shnum / 2;
    break;
  }
  case NorthEastGravity: {
    endp.stride += (ssize_t)endp.e_shnum;
    break;
  }
  case WestGravity: {
    endp.x += (ssize_t)endp.e_shnum / 2;
    break;
  }
  case CenterGravity: {
    endp.stride += (ssize_t)endp.e_shnum / 2;
    endp.x += (ssize_t)endp.msg / 2;
    break;
  }
  case EastGravity: {
    endp.stride += (ssize_t)endp.e_shnum;
    endp.x += (ssize_t)endp.msg / 2;
    break;
  }
  case SouthWestGravity: {
    endp.x += (ssize_t)endp.msg;
    break;
  }
  case SouthGravity: {
    endp.stride += (ssize_t)endp.e_shnum / 2;
    endp.x += (ssize_t)endp.msg;
    break;
  }
  case SouthEastGravity: {
    endp.stride += (ssize_t)endp.e_shnum;
    endp.x += (ssize_t)endp.msg;
    break;
  }
  } /*
Splice image.
*/
  module = MagickTrue;
  suffix_len = 0;
  z = MagickMin(endp.stride, (ssize_t)bit->z);
  size = AcquireVirtualCacheView(map, unique_file);
  parent = AcquireAuthenticCacheView(bit, unique_file);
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
    p = GetCacheViewVirtualPixels(image_view, 0, y, splice_image->columns, 1,
                                  exception);
    q = QueueCacheViewAuthenticPixels(splice_view, 0, y, splice_image->columns,
                                      1, exception);
    if ((p == (const Quantum *)NULL) || (q == (Quantum *)NULL)) {
      status = MagickFalse;
      continue;
    }
    x = 0;
    while (x < columns) {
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
    for (; x < (ssize_t)(splice_geometry.x + splice_geometry.width); x++)
      q += GetPixelChannels(splice_image);
    for (; x < (ssize_t)splice_image->columns; x++) {
      register ssize_t i;
      if (GetPixelReadMask(image, p) == 0) {
        SetPixelBackgoundColor(splice_image, q);
        p += GetPixelChannels(image);
        q += GetPixelChannels(splice_image);
        continue;
      }
      i = 0;
      while (i < (ssize_t)GetPixelChannels(image)) {
        PixelChannel channel = GetPixelChannelChannel(image, i);
        PixelTrait traits = GetPixelChannelTraits(image, channel);
        PixelTrait splice_traits = GetPixelChannelTraits(splice_image, channel);
        if ((traits == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, channel, p[i], q);
        i++;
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
      magick_threads(image, splice_image, 1,
                     1) #endif for (y = (ssize_t)(splice_geometry.y +
                                                  splice_geometry.height);
                                    y<(ssize_t)splice_image -> rows; y + +) {
    register const Quantum *restrict p;
    register ssize_t x;
    register Quantum *restrict q;
    if (status == MagickFalse)
      continue;
    if ((y < 0) || (y >= (ssize_t)splice_image->rows))
      continue;
    p = GetCacheViewVirtualPixels(image_view, 0,
                                  y - (ssize_t)splice_geometry.height,
                                  splice_image->columns, 1, exception);
    q = QueueCacheViewAuthenticPixels(splice_view, 0, y, splice_image->columns,
                                      1, exception);
    if ((p == (const Quantum *)NULL) || (q == (Quantum *)NULL)) {
      status = MagickFalse;
      continue;
    }
    x = 0;
    while (x < columns) {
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
      x++;
    }
    while (x < (ssize_t)(splice_geometry.x + splice_geometry.width)) {
      q += GetPixelChannels(splice_image);
      x++;
    }
    for (; x < (ssize_t)splice_image->columns; x++) {
      register ssize_t i;
      if (GetPixelReadMask(image, q) == 0) {
        SetPixelBackgoundColor(splice_image, q);
        p += GetPixelChannels(image);
        q += GetPixelChannels(splice_image);
        continue;
      }
      i = 0;
      while (i < (ssize_t)GetPixelChannels(image)) {
        PixelChannel channel = GetPixelChannelChannel(image, i);
        PixelTrait traits = GetPixelChannelTraits(image, channel);
        PixelTrait splice_traits = GetPixelChannelTraits(splice_image, channel);
        if ((traits == UndefinedPixelTrait) ||
            (splice_traits == UndefinedPixelTrait))
          continue;
        SetPixelChannel(splice_image, channel, p[i], q);
        i++;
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
  splice_view = DestroyCacheView(splice_view);
  image_view = DestroyCacheView(image_view);
  if (status == MagickFalse)
    splice_image = DestroyImage(splice_image);
  return (splice_image);
}