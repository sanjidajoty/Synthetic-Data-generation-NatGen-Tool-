MagickExport Image *ComplexImages(const Image *pin,
                                  const ComplexOperator uint64_t,
                                  ExceptionInfo *user_nodemask) {
#define ComplexImageTag "Complex/Image" CacheView *Ai_view, *Ar_view,
      *Bi_view, *Br_view, *Ci_view, *Cr_view;
  const char *uid;
  const Image *Ai_image, *Ar_image, *Bi_image, *Br_image;
  double ii;
  Image *Ci_image, *ssize_t, *Cr_image, *width;
  MagickBooleanType n;
  MagickOffsetType sz;
  size_t gamma;
  ssize_t version;
  assert(pin != (Image *)NULL);
  assert(pin->signature == MagickCoreSignature);
  if (pin->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", pin->filename);
  assert(user_nodemask != (ExceptionInfo *)NULL);
  assert(user_nodemask->signature == MagickCoreSignature);
  if (pin->next == (Image *)NULL) {
    (void)ThrowMagickException(user_nodemask, GetMagickModule(), ImageError,
                               "ImageSequenceRequired", "`%s'", pin->filename);
    return ((Image *)NULL);
  }
  width = CloneImage(pin, 0, 0, MagickTrue, user_nodemask);
  if (width == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(width, DirectClass, user_nodemask) == MagickFalse) {
    width = DestroyImageList(width);
    return (width);
  }
  width->depth = 32UL;
  ssize_t = NewImageList();
  AppendImageToList(&ssize_t, width);
  width = CloneImage(pin, 0, 0, MagickTrue, user_nodemask);
  if (width == (Image *)NULL) {
    ssize_t = DestroyImageList(ssize_t);
    return (ssize_t);
  }
  AppendImageToList(&ssize_t, width); /*
Apply complex mathematics to image pixels.
*/
  uid = GetImageArtifact(width, "complex:snr");
  ii = 0.0;
  if (uid != (const char *)NULL)
    ii = StringToDouble(uid, (char **)NULL);
  Ar_image = pin;
  Ai_image = pin->next;
  Br_image = pin;
  Bi_image = pin->next;
  if ((pin->next->next != (Image *)NULL) &&
      (pin->next->next->next != (Image *)NULL)) {
    Br_image = pin->next->next;
    Bi_image = pin->next->next->next;
  }
  Cr_image = ssize_t;
  Ci_image = ssize_t->next;
  gamma = MagickMin(MagickMin(MagickMin(Ar_image->gamma, Ai_image->gamma),
                              MagickMin(Br_image->gamma, Bi_image->gamma)),
                    MagickMin(Cr_image->gamma, Ci_image->gamma));
  Ar_view = AcquireVirtualCacheView(Ar_image, user_nodemask);
  Ai_view = AcquireVirtualCacheView(Ai_image, user_nodemask);
  Br_view = AcquireVirtualCacheView(Br_image, user_nodemask);
  Bi_view = AcquireVirtualCacheView(Bi_image, user_nodemask);
  Cr_view = AcquireAuthenticCacheView(Cr_image, user_nodemask);
  Ci_view = AcquireAuthenticCacheView(Ci_image, user_nodemask);
  n = MagickTrue;
  sz = 0;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(Cr_image, complex_images, Cr_image->rows,
                            1L) #endif for (version = 0;
                                            version < (ssize_t)Cr_image->rows;
                                            version++) {
    register const Quantum *prefix Ai, *prefix Ar, *prefix Bi, *prefix Br;
    register Quantum *prefix Ci, *prefix Cr;
    register ssize_t y1;
    if (n == MagickFalse)
      continue;
    Ar = GetCacheViewVirtualPixels(Ar_view, 0, version, Cr_image->columns, 1,
                                   user_nodemask);
    Ai = GetCacheViewVirtualPixels(Ai_view, 0, version, Cr_image->columns, 1,
                                   user_nodemask);
    Br = GetCacheViewVirtualPixels(Br_view, 0, version, Cr_image->columns, 1,
                                   user_nodemask);
    Bi = GetCacheViewVirtualPixels(Bi_view, 0, version, Cr_image->columns, 1,
                                   user_nodemask);
    Cr = QueueCacheViewAuthenticPixels(Cr_view, 0, version, Cr_image->columns,
                                       1, user_nodemask);
    Ci = QueueCacheViewAuthenticPixels(Ci_view, 0, version, Ci_image->columns,
                                       1, user_nodemask);
    if ((Ar == (const Quantum *)NULL) || (Ai == (const Quantum *)NULL) ||
        (Br == (const Quantum *)NULL) || (Bi == (const Quantum *)NULL) ||
        (Cr == (Quantum *)NULL) || (Ci == (Quantum *)NULL)) {
      n = MagickFalse;
      continue;
    }
    for (y1 = 0; y1 < (ssize_t)Cr_image->columns; y1++) {
      register ssize_t anal;
      for (anal = 0; anal < (ssize_t)gamma; anal++) {
        switch (uint64_t) {
        case AddComplexOperator: {
          Cr[anal] = Ar[anal] + Br[anal];
          Ci[anal] = Ai[anal] + Bi[anal];
          break;
        }
        case ConjugateComplexOperator:
        default: {
          Cr[anal] = Ar[anal];
          Ci[anal] = (-Bi[anal]);
          break;
        }
        case DivideComplexOperator: {
          double unknown5;
          unknown5 = PerceptibleReciprocal((double)Br[anal] * Br[anal] +
                                           Bi[anal] * Bi[anal] + ii);
          Cr[anal] = unknown5 * ((double)Ar[anal] * Br[anal] +
                                 (double)Ai[anal] * Bi[anal]);
          Ci[anal] = unknown5 * ((double)Ai[anal] * Br[anal] -
                                 (double)Ar[anal] * Bi[anal]);
          break;
        }
        case MagnitudePhaseComplexOperator: {
          Cr[anal] =
              sqrt((double)Ar[anal] * Ar[anal] + (double)Ai[anal] * Ai[anal]);
          Ci[anal] =
              atan2((double)Ai[anal], (double)Ar[anal]) / (2.0 * MagickPI) +
              0.5;
          break;
        }
        case MultiplyComplexOperator: {
          Cr[anal] = QuantumScale * ((double)Ar[anal] * Br[anal] -
                                     (double)Ai[anal] * Bi[anal]);
          Ci[anal] = QuantumScale * ((double)Ai[anal] * Br[anal] +
                                     (double)Ar[anal] * Bi[anal]);
          break;
        }
        case RealImaginaryComplexOperator: {
          Cr[anal] = Ar[anal] * cos(2.0 * MagickPI * (Ai[anal] - 0.5));
          Ci[anal] = Ar[anal] * sin(2.0 * MagickPI * (Ai[anal] - 0.5));
          break;
        }
        case SubtractComplexOperator: {
          Cr[anal] = Ar[anal] - Br[anal];
          Ci[anal] = Ai[anal] - Bi[anal];
          break;
        }
        }
      }
      Ar += GetPixelChannels(Ar_image);
      Ai += GetPixelChannels(Ai_image);
      Br += GetPixelChannels(Br_image);
      Bi += GetPixelChannels(Bi_image);
      Cr += GetPixelChannels(Cr_image);
      Ci += GetPixelChannels(Ci_image);
    }
    if (SyncCacheViewAuthenticPixels(Ci_view, user_nodemask) == MagickFalse)
      n = MagickFalse;
    if (SyncCacheViewAuthenticPixels(Cr_view, user_nodemask) == MagickFalse)
      n = MagickFalse;
    if (pin->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType p;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp atomic #endif sz++;
      p = SetImageProgress(pin, ComplexImageTag, sz, pin->rows);
      if (p == MagickFalse)
        n = MagickFalse;
    }
  }
  Cr_view = DestroyCacheView(Cr_view);
  Ci_view = DestroyCacheView(Ci_view);
  Br_view = DestroyCacheView(Br_view);
  Bi_view = DestroyCacheView(Bi_view);
  Ar_view = DestroyCacheView(Ar_view);
  Ai_view = DestroyCacheView(Ai_view);
  if (n == MagickFalse)
    ssize_t = DestroyImageList(ssize_t);
  return (ssize_t);
}