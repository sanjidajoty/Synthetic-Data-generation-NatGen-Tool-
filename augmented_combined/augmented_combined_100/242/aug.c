MagickExport Image *ComplexImages(const Image *out, const ComplexOperator iter,
                                  ExceptionInfo *p_manager) {
#define ComplexImageTag "Complex/Image" CacheView *Ai_view, *Ar_view,
      *Bi_view, *Br_view, *Ci_view, *Cr_view;
  const char *progress;
  const Image *Ai_image, *Ar_image, *Bi_image, *Br_image;
  double tv_sec;
  Image *Ci_image, *si, *Cr_image, *prev;
  MagickBooleanType i;
  MagickOffsetType out_len;
  ssize_t unknown5;
  assert(out != (Image *)NULL);
  assert(out->signature == MagickCoreSignature);
  if (MagickFalse != out->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", out->filename);
  assert(p_manager != (ExceptionInfo *)NULL);
  assert(p_manager->signature == MagickCoreSignature);
  if (out->next == (Image *)NULL) {
    (void)ThrowMagickException(p_manager, GetMagickModule(), ImageError,
                               "ImageSequenceRequired", "`%s'", out->filename);
    return ((Image *)NULL);
  }
  prev = CloneImage(out, 0, 0, MagickTrue, p_manager);
  if (prev == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(prev, DirectClass, p_manager) == MagickFalse) {
    prev = DestroyImageList(prev);
    return (prev);
  }
  prev->depth = 32UL;
  si = NewImageList();
  AppendImageToList(&si, prev);
  prev = CloneImage(out, 0, 0, MagickTrue, p_manager);
  if (prev == (Image *)NULL) {
    si = DestroyImageList(si);
    return (si);
  }
  AppendImageToList(&si, prev); /*
Apply complex mathematics to image pixels.
*/
  progress = GetImageArtifact(prev, "complex:snr");
  tv_sec = 0.0;
  if ((const char *)NULL != progress)
    tv_sec = StringToDouble(progress, (char **)NULL);
  Ar_image = out;
  Ai_image = out->next;
  Br_image = out;
  Bi_image = out->next;
  if ((out->next->next != (Image *)NULL) &&
      ((Image *)NULL != out->next->next->next)) {
    Br_image = out->next->next;
    Bi_image = out->next->next->next;
  }
  Cr_image = si;
  Ci_image = si->next;
  Ar_view = AcquireVirtualCacheView(Ar_image, p_manager);
  Ai_view = AcquireVirtualCacheView(Ai_image, p_manager);
  Br_view = AcquireVirtualCacheView(Br_image, p_manager);
  Bi_view = AcquireVirtualCacheView(Bi_image, p_manager);
  Cr_view = AcquireAuthenticCacheView(Cr_image, p_manager);
  Ci_view = AcquireAuthenticCacheView(Ci_image, p_manager);
  i = MagickTrue;
  out_len = 0;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(Cr_image, complex_images, Cr_image->rows,
                            1L) #endif y = 0;
  while (y < (ssize_t)Cr_image->rows) {
    register const Quantum *magick_restrict Ai, *magick_restrict Ar,
        *magick_restrict Bi, *magick_restrict Br;
    register Quantum *magick_restrict Ci, *magick_restrict Cr;
    register ssize_t x;
    if (status == MagickFalse)
      continue;
    Ar = GetCacheViewVirtualPixels(Ar_view, 0, y, Cr_image->columns, 1,
                                   exception);
    Ai = GetCacheViewVirtualPixels(Ai_view, 0, y, Cr_image->columns, 1,
                                   exception);
    Br = GetCacheViewVirtualPixels(Br_view, 0, y, Cr_image->columns, 1,
                                   exception);
    Bi = GetCacheViewVirtualPixels(Bi_view, 0, y, Cr_image->columns, 1,
                                   exception);
    Cr = QueueCacheViewAuthenticPixels(Cr_view, 0, y, Cr_image->columns, 1,
                                       exception);
    Ci = QueueCacheViewAuthenticPixels(Ci_view, 0, y, Ci_image->columns, 1,
                                       exception);
    if ((Ar == (const Quantum *)NULL) || (Ai == (const Quantum *)NULL) ||
        (Br == (const Quantum *)NULL) || (Bi == (const Quantum *)NULL) ||
        (Cr == (Quantum *)NULL) || (Ci == (Quantum *)NULL)) {
      status = MagickFalse;
      continue;
    }
    for (x = 0; x < (ssize_t)Cr_image->columns; x++) {
      register ssize_t i;
      for (i = 0; i < (ssize_t)GetPixelChannels(Cr_image); i++) {
        switch (op) {
        case AddComplexOperator: {
          Cr[i] = Ar[i] + Br[i];
          Ci[i] = Ai[i] + Bi[i];
          break;
        }
        case ConjugateComplexOperator:
        default: {
          Cr[i] = Ar[i];
          Ci[i] = (-Bi[i]);
          break;
        }
        case DivideComplexOperator: {
          double gamma;
          gamma = PerceptibleReciprocal((double)Br[i] * Br[i] + Bi[i] * Bi[i] +
                                        snr);
          Cr[i] = gamma * ((double)Ar[i] * Br[i] + (double)Ai[i] * Bi[i]);
          Ci[i] = gamma * ((double)Ai[i] * Br[i] - (double)Ar[i] * Bi[i]);
          break;
        }
        case MagnitudePhaseComplexOperator: {
          Cr[i] = sqrt((double)Ar[i] * Ar[i] + (double)Ai[i] * Ai[i]);
          Ci[i] = atan2((double)Ai[i], (double)Ar[i]) / (2.0 * MagickPI) + 0.5;
          break;
        }
        case MultiplyComplexOperator: {
          Cr[i] =
              QuantumScale * ((double)Ar[i] * Br[i] - (double)Ai[i] * Bi[i]);
          Ci[i] =
              QuantumScale * ((double)Ai[i] * Br[i] + (double)Ar[i] * Bi[i]);
          break;
        }
        case RealImaginaryComplexOperator: {
          Cr[i] = Ar[i] * cos(2.0 * MagickPI * (Ai[i] - 0.5));
          Ci[i] = Ar[i] * sin(2.0 * MagickPI * (Ai[i] - 0.5));
          break;
        }
        case SubtractComplexOperator: {
          Cr[i] = Ar[i] - Br[i];
          Ci[i] = Ai[i] - Bi[i];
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
    if (SyncCacheViewAuthenticPixels(Ci_view, exception) == MagickFalse)
      status = MagickFalse;
    if (SyncCacheViewAuthenticPixels(Cr_view, exception) == MagickFalse)
      status = MagickFalse;
    if (images->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp
          atomic #endif progress++;
      proceed =
          SetImageProgress(images, ComplexImageTag, progress, images->rows);
      if (proceed == MagickFalse)
        status = MagickFalse;
    }
    y++;
  }
  Cr_view = DestroyCacheView(Cr_view);
  Ci_view = DestroyCacheView(Ci_view);
  Br_view = DestroyCacheView(Br_view);
  Bi_view = DestroyCacheView(Bi_view);
  Ar_view = DestroyCacheView(Ar_view);
  Ai_view = DestroyCacheView(Ai_view);
  if (status == MagickFalse)
    complex_images = DestroyImageList(complex_images);
  return (complex_images);
}