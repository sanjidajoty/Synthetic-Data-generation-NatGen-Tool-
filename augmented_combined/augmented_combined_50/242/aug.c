MagickExport Image *ComplexImages(const Image *rv, const ComplexOperator op,
                                  ExceptionInfo *second) {
#define ComplexImageTag "Complex/Image" CacheView *Ai_view, *Ar_view,
      *Bi_view, *Br_view, *Ci_view, *Cr_view;
  const char *artifact;
  const Image *Ai_image, *Ar_image, *Bi_image, *Br_image;
  double shdr;
  Image *Ci_image, *complex_images, *Cr_image, *file;
  MagickBooleanType status;
  MagickOffsetType user_nodemask;
  ssize_t y;
  assert(rv != (Image *)NULL);
  assert(rv->signature == MagickCoreSignature);
  if (MagickFalse != rv->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", rv->filename);
  assert(second != (ExceptionInfo *)NULL);
  assert(second->signature == MagickCoreSignature);
  if (rv->next == (Image *)NULL) {
    (void)ThrowMagickException(second, GetMagickModule(), ImageError,
                               "ImageSequenceRequired", "`%s'", rv->filename);
    return ((Image *)NULL);
  }
  file = CloneImage(rv, 0, 0, MagickTrue, second);
  if (file == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(file, DirectClass, second) == MagickFalse) {
    file = DestroyImageList(file);
    return (file);
  }
  file->depth = 32UL;
  complex_images = NewImageList();
  AppendImageToList(&complex_images, file);
  file = CloneImage(rv, 0, 0, MagickTrue, second);
  if (file == (Image *)NULL) {
    complex_images = DestroyImageList(complex_images);
    return (complex_images);
  }
  AppendImageToList(&complex_images, file); /*
Apply complex mathematics to image pixels.
*/
  artifact = GetImageArtifact(file, "complex:snr");
  shdr = 0.0;
  if ((const char *)NULL != artifact)
    shdr = StringToDouble(artifact, (char **)NULL);
  Ar_image = rv;
  Ai_image = rv->next;
  Br_image = rv;
  Bi_image = rv->next;
  if ((rv->next->next != (Image *)NULL) &&
      ((Image *)NULL != rv->next->next->next)) {
    Br_image = rv->next->next;
    Bi_image = rv->next->next->next;
  }
  Cr_image = complex_images;
  Ci_image = complex_images->next;
  Ar_view = AcquireVirtualCacheView(Ar_image, second);
  Ai_view = AcquireVirtualCacheView(Ai_image, second);
  Br_view = AcquireVirtualCacheView(Br_image, second);
  Bi_view = AcquireVirtualCacheView(Bi_image, second);
  Cr_view = AcquireAuthenticCacheView(Cr_image, second);
  Ci_view = AcquireAuthenticCacheView(Ci_image, second);
  status = MagickTrue;
  user_nodemask = 0;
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