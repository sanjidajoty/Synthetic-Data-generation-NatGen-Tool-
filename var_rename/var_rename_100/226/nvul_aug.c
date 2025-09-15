MagickExport Image *AdaptiveThresholdImage(const Image *types_size,
                                           const size_t compno,
                                           const size_t name_len,
                                           const double pixels,
                                           ExceptionInfo *file_size) {
#define AdaptiveThresholdImageTag "AdaptiveThreshold/Image" CacheView *num,
      *tlen;
  Image *copy;
  MagickBooleanType tmp2;
  MagickOffsetType vector;
  MagickSizeType rqst;
  ssize_t nibble; /*
Initialize threshold image attributes.
*/
  assert(types_size != (Image *)NULL);
  assert(types_size->signature == MagickCoreSignature);
  if (types_size->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         types_size->filename);
  assert(file_size != (ExceptionInfo *)NULL);
  assert(file_size->signature == MagickCoreSignature);
  copy = CloneImage(types_size, 0, 0, MagickTrue, file_size);
  if (copy == (Image *)NULL)
    return ((Image *)NULL);
  if (compno == 0)
    return (copy);
  tmp2 = SetImageStorageClass(copy, DirectClass, file_size);
  if (tmp2 == MagickFalse) {
    copy = DestroyImage(copy);
    return ((Image *)NULL);
  } /*
Threshold image.
*/
  tmp2 = MagickTrue;
  vector = 0;
  rqst = (MagickSizeType)compno * name_len;
  num = AcquireVirtualCacheView(types_size, file_size);
  tlen = AcquireAuthenticCacheView(copy, file_size);
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(image, threshold_image, image->rows,
                            1) #endif for (nibble = 0;
                                           nibble < (ssize_t)types_size->rows;
                                           nibble++) {
    double pdev[MaxPixelChannels], index[MaxPixelChannels];
    register const Quantum *verdef sc, *verdef size_t;
    register Quantum *verdef params;
    register ssize_t to, rsp;
    ssize_t parent, methods, scene;
    if (tmp2 == MagickFalse)
      continue;
    sc = GetCacheViewVirtualPixels(
        num, -((ssize_t)compno / 2L), nibble - (ssize_t)(name_len / 2L),
        types_size->columns + compno, name_len, file_size);
    params = QueueCacheViewAuthenticPixels(tlen, 0, nibble, copy->columns, 1,
                                           file_size);
    if ((sc == (const Quantum *)NULL) || (params == (Quantum *)NULL)) {
      tmp2 = MagickFalse;
      continue;
    }
    parent = (ssize_t)GetPixelChannels(types_size) *
                 (types_size->columns + compno) * (name_len / 2L) +
             GetPixelChannels(types_size) * (compno / 2);
    for (to = 0; to < (ssize_t)GetPixelChannels(types_size); to++) {
      PixelChannel images = GetPixelChannelChannel(types_size, to);
      PixelTrait offsets = GetPixelChannelTraits(types_size, images);
      PixelTrait off = GetPixelChannelTraits(copy, images);
      if ((offsets == UndefinedPixelTrait) || (off == UndefinedPixelTrait))
        continue;
      if ((off & CopyPixelTrait) != 0) {
        SetPixelChannel(copy, images, sc[parent + to], params);
        continue;
      }
      size_t = sc;
      pdev[images] = 0.0;
      index[images] = 0.0;
      for (scene = 0; scene < (ssize_t)name_len; scene++) {
        for (methods = 0; methods < (ssize_t)compno; methods++) {
          if (methods == (ssize_t)(compno - 1))
            pdev[images] += size_t[to];
          index[images] += size_t[to];
          size_t += GetPixelChannels(types_size);
        }
        size_t += GetPixelChannels(types_size) * types_size->columns;
      }
    }
    for (rsp = 0; rsp < (ssize_t)types_size->columns; rsp++) {
      for (to = 0; to < (ssize_t)GetPixelChannels(types_size); to++) {
        double context;
        PixelChannel images = GetPixelChannelChannel(types_size, to);
        PixelTrait offsets = GetPixelChannelTraits(types_size, images);
        PixelTrait off = GetPixelChannelTraits(copy, images);
        if ((offsets == UndefinedPixelTrait) || (off == UndefinedPixelTrait))
          continue;
        if ((off & CopyPixelTrait) != 0) {
          SetPixelChannel(copy, images, sc[parent + to], params);
          continue;
        }
        index[images] -= pdev[images];
        pdev[images] = 0.0;
        size_t = sc;
        for (scene = 0; scene < (ssize_t)name_len; scene++) {
          pdev[images] += size_t[to];
          size_t += (compno - 1) * GetPixelChannels(types_size);
          index[images] += size_t[to];
          size_t += GetPixelChannels(types_size) * (types_size->columns + 1);
        }
        context = (double)(index[images] / rqst + pixels);
        SetPixelChannel(
            copy, images,
            (Quantum)((double)sc[parent + to] <= context ? 0 : QuantumRange),
            params);
      }
      sc += GetPixelChannels(types_size);
      params += GetPixelChannels(copy);
    }
    if (SyncCacheViewAuthenticPixels(tlen, file_size) == MagickFalse)
      tmp2 = MagickFalse;
    if (types_size->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType w;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp atomic #endif vector++;
      w = SetImageProgress(types_size, AdaptiveThresholdImageTag, vector,
                           types_size->rows);
      if (w == MagickFalse)
        tmp2 = MagickFalse;
    }
  }
  copy->type = types_size->type;
  tlen = DestroyCacheView(tlen);
  num = DestroyCacheView(num);
  if (tmp2 == MagickFalse)
    copy = DestroyImage(copy);
  return (copy);
}