MagickExport Image *ComplexImages(const Image *ptr,
                                  const ComplexOperator retval,
                                  ExceptionInfo *exception) {
#define ComplexImageTag "Complex/Image" CacheView *Ai_view, *Ar_view,
      *Bi_view, *Br_view, *Ci_view, *Cr_view;
  const char *p_image;
  const Image *Ai_image, *Ar_image, *Bi_image, *Br_image;
  double snr;
  Image *Ci_image, *complex_images, *Cr_image, *range;
  MagickBooleanType aux;
  MagickOffsetType progress;
  ssize_t channel;
  assert(ptr != (Image *)NULL);
  assert(ptr->signature == MagickCoreSignature);
  if (ptr->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", ptr->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickCoreSignature);
  if (ptr->next == (Image *)NULL) {
    (void)ThrowMagickException(exception, GetMagickModule(), ImageError,
                               "ImageSequenceRequired", "`%s'", ptr->filename);
    return ((Image *)NULL);
  }
  range = CloneImage(ptr, 0, 0, MagickTrue, exception);
  if (range == (Image *)NULL)
    return ((Image *)NULL);
  if (SetImageStorageClass(range, DirectClass, exception) == MagickFalse) {
    range = DestroyImageList(range);
    return (range);
  }
  range->depth = 32UL;
  complex_images = NewImageList();
  AppendImageToList(&complex_images, range);
  range = CloneImage(ptr, 0, 0, MagickTrue, exception);
  if (range == (Image *)NULL) {
    complex_images = DestroyImageList(complex_images);
    return (complex_images);
  }
  AppendImageToList(&complex_images, range); /*
Apply complex mathematics to image pixels.
*/
  p_image = GetImageArtifact(range, "complex:snr");
  snr = 0.0;
  if (p_image != (const char *)NULL)
    snr = StringToDouble(p_image, (char **)NULL);
  Ar_image = ptr;
  Ai_image = ptr->next;
  Br_image = ptr;
  Bi_image = ptr->next;
  if ((ptr->next->next != (Image *)NULL) &&
      (ptr->next->next->next != (Image *)NULL)) {
    Br_image = ptr->next->next;
    Bi_image = ptr->next->next->next;
  }
  Cr_image = complex_images;
  Ci_image = complex_images->next;
  Ar_view = AcquireVirtualCacheView(Ar_image, exception);
  Ai_view = AcquireVirtualCacheView(Ai_image, exception);
  Br_view = AcquireVirtualCacheView(Br_image, exception);
  Bi_view = AcquireVirtualCacheView(Bi_image, exception);
  Cr_view = AcquireAuthenticCacheView(Cr_image, exception);
  Ci_view = AcquireAuthenticCacheView(Ci_image, exception);
  aux = MagickTrue;
  progress = 0;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp parallel for schedule(
      static) shared(progress, status)
      magick_number_threads(Cr_image, complex_images, Cr_image->rows,
                            1L) #endif for (channel = 0;
                                            channel < (ssize_t)Cr_image->rows;
                                            channel++) {
    register const Quantum *cmd Ai, *cmd Ar, *cmd Bi, *cmd Br;
    register Quantum *cmd Ci, *cmd Cr;
    register ssize_t x;
    if (aux == MagickFalse)
      continue;
    Ar = GetCacheViewVirtualPixels(Ar_view, 0, channel, Cr_image->columns, 1,
                                   exception);
    Ai = GetCacheViewVirtualPixels(Ai_view, 0, channel, Cr_image->columns, 1,
                                   exception);
    Br = GetCacheViewVirtualPixels(Br_view, 0, channel, Cr_image->columns, 1,
                                   exception);
    Bi = GetCacheViewVirtualPixels(Bi_view, 0, channel, Cr_image->columns, 1,
                                   exception);
    Cr = QueueCacheViewAuthenticPixels(Cr_view, 0, channel, Cr_image->columns,
                                       1, exception);
    Ci = QueueCacheViewAuthenticPixels(Ci_view, 0, channel, Ci_image->columns,
                                       1, exception);
    if ((Ar == (const Quantum *)NULL) || (Ai == (const Quantum *)NULL) ||
        (Br == (const Quantum *)NULL) || (Bi == (const Quantum *)NULL) ||
        (Cr == (Quantum *)NULL) || (Ci == (Quantum *)NULL)) {
      aux = MagickFalse;
      continue;
    }
    for (x = 0; x < (ssize_t)Cr_image->columns; x++) {
      register ssize_t buf_len;
      for (buf_len = 0; buf_len < (ssize_t)GetPixelChannels(Cr_image);
           buf_len++) {
        switch (retval) {
        case AddComplexOperator: {
          Cr[buf_len] = Ar[buf_len] + Br[buf_len];
          Ci[buf_len] = Ai[buf_len] + Bi[buf_len];
          break;
        }
        case ConjugateComplexOperator:
        default: {
          Cr[buf_len] = Ar[buf_len];
          Ci[buf_len] = (-Bi[buf_len]);
          break;
        }
        case DivideComplexOperator: {
          double gamma;
          gamma = PerceptibleReciprocal((double)Br[buf_len] * Br[buf_len] +
                                        Bi[buf_len] * Bi[buf_len] + snr);
          Cr[buf_len] = gamma * ((double)Ar[buf_len] * Br[buf_len] +
                                 (double)Ai[buf_len] * Bi[buf_len]);
          Ci[buf_len] = gamma * ((double)Ai[buf_len] * Br[buf_len] -
                                 (double)Ar[buf_len] * Bi[buf_len]);
          break;
        }
        case MagnitudePhaseComplexOperator: {
          Cr[buf_len] = sqrt((double)Ar[buf_len] * Ar[buf_len] +
                             (double)Ai[buf_len] * Ai[buf_len]);
          Ci[buf_len] = atan2((double)Ai[buf_len], (double)Ar[buf_len]) /
                            (2.0 * MagickPI) +
                        0.5;
          break;
        }
        case MultiplyComplexOperator: {
          Cr[buf_len] = QuantumScale * ((double)Ar[buf_len] * Br[buf_len] -
                                        (double)Ai[buf_len] * Bi[buf_len]);
          Ci[buf_len] = QuantumScale * ((double)Ai[buf_len] * Br[buf_len] +
                                        (double)Ar[buf_len] * Bi[buf_len]);
          break;
        }
        case RealImaginaryComplexOperator: {
          Cr[buf_len] = Ar[buf_len] * cos(2.0 * MagickPI * (Ai[buf_len] - 0.5));
          Ci[buf_len] = Ar[buf_len] * sin(2.0 * MagickPI * (Ai[buf_len] - 0.5));
          break;
        }
        case SubtractComplexOperator: {
          Cr[buf_len] = Ar[buf_len] - Br[buf_len];
          Ci[buf_len] = Ai[buf_len] - Bi[buf_len];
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
      aux = MagickFalse;
    if (SyncCacheViewAuthenticPixels(Cr_view, exception) == MagickFalse)
      aux = MagickFalse;
    if (ptr->progress_monitor != (MagickProgressMonitor)NULL) {
      MagickBooleanType proceed;
#if defined(MAGICKCORE_OPENMP_SUPPORT) #pragma omp
          atomic #endif progress++;
      proceed = SetImageProgress(ptr, ComplexImageTag, progress, ptr->rows);
      if (proceed == MagickFalse)
        aux = MagickFalse;
    }
  }
  Cr_view = DestroyCacheView(Cr_view);
  Ci_view = DestroyCacheView(Ci_view);
  Br_view = DestroyCacheView(Br_view);
  Bi_view = DestroyCacheView(Bi_view);
  Ar_view = DestroyCacheView(Ar_view);
  Ai_view = DestroyCacheView(Ai_view);
  if (aux == MagickFalse)
    complex_images = DestroyImageList(complex_images);
  return (complex_images);
}